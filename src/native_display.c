#include "native_display.h"
#include "log.h"
#include "native_ui.h"
#include "util.h"
#include <stdint.h>
#include <string.h>

/* Read by the web thread; written by the main thread. */
static int available, video_error, pad_error, last_buttons, active_page;
static unsigned frames;
#define LOAD(v) __atomic_load_n(&(v), __ATOMIC_RELAXED)
#define STORE(v, x) __atomic_store_n(&(v), (x), __ATOMIC_RELAXED)
void native_display_json(jb_t *b)
{
    jb_printf(b,
              "\"native_ui\":{\"available\":%s,\"video_error\":%d,\"pad_error\":%d,\"frames\":%u,\"buttons\":"
              "%d,\"page\":%d}",
              LOAD(available) ? "true" : "false", LOAD(video_error), LOAD(pad_error), LOAD(frames),
              LOAD(last_buttons), LOAD(active_page));
}
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_NATIVE_DISPLAY)
#ifdef PS4DM_TEST_NATIVE_DISPLAY
#include "native_display_test_abi.h"
#else
#include <orbis/Pad.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <orbis/_types/user.h>
#include <orbis/libkernel.h>
#endif
_Static_assert(UI_CROSS == ORBIS_PAD_BUTTON_CROSS && UI_R1 == ORBIS_PAD_BUTTON_R1 && UI_L2 == ORBIS_PAD_BUTTON_L2,
               "Controller mask mismatch");

static int video = -1, pad = -1, registered, allocated, usable, front, redraw;
static off_t memory_offset;
static void *memory;
static const size_t memory_size = 0x1000000, buffer_stride = 0x800000;
static int64_t pending = -1, next_flip;
static long long pending_at, last_draw, last_repeat, retry_at;
static uint32_t previous;

static int result(const char *stage, int value)
{
    log_line("native-video: %s result=0x%08x", stage, (unsigned)value);
    if (value < 0)
        STORE(video_error, value);
    return value >= 0;
}
static void open_pad(void)
{
    OrbisUserServiceInitializeParams params = {.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST};
    int r = sceUserServiceInitialize(&params);
    log_line("native-pad: user initialize=0x%08x", (unsigned)r);
    int user = -1;
    r = sceUserServiceGetInitialUser(&user);
    if (r < 0)
    {
        STORE(pad_error, r);
        return;
    }
    r = scePadInit();
    log_line("native-pad: initialize=0x%08x", (unsigned)r);
    /* An already initialized library may still provide a valid handle. */
    pad = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    STORE(pad_error, pad < 0 ? pad : 0);
    log_line("native-pad: open user=%d handle=%d", user, pad);
}
int native_display_init(const char *root, const char *address)
{
    if (!native_ui_init(root, address))
    {
        STORE(video_error, -1);
        return 0;
    }
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
    video = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, NULL);
    if (!result("open", video))
        return 0;
    int r = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), memory_size, 0x200000, 3,
                                          &memory_offset);
    if (!result("allocate", r))
        goto fail;
    allocated = 1;
    r = sceKernelMapDirectMemory(&memory, memory_size, 0x33, 0, memory_offset, 0x200000);
    if (!result("map", r))
        goto fail;
    memset(memory, 0, memory_size);
    void *buffers[] = {memory, (char *)memory + buffer_stride};
    OrbisVideoOutBufferAttribute attr;
    memset(&attr, 0, sizeof(attr));
    /* B8G8R8A8 sRGB, linear tiling; same allocation/format as the OpenOrbis sample. */
    sceVideoOutSetBufferAttribute(&attr, 0x80000000, 1, 0, NATIVE_WIDTH, NATIVE_HEIGHT, NATIVE_WIDTH);
    r = sceVideoOutRegisterBuffers(video, 0, buffers, 2, &attr);
    if (!result("register buffers", r))
        goto fail;
    registered = 1;
    r = sceVideoOutSetFlipRate(video, 0);
    if (!result("flip rate", r))
        goto fail;
    open_pad();
    usable = 1;
    front = 1;
    pending = -1;
    next_flip = 1;
    last_draw = 0;
    previous = 0;
    redraw = 1;
    STORE(available, 1);
    log_line("native-video: initialized 1920x1080 with two buffers");
    return 1;
fail:
    native_display_stop();
    return 0;
}
void native_display_tick(void)
{
    if (!usable)
        return;
    long long now = now_ms();
    uint32_t buttons = 0, edge = 0;
    if (pad < 0 && now >= retry_at)
    {
        retry_at = now + 3000;
        open_pad();
    }
    if (pad >= 0)
    {
        OrbisPadData state;
        memset(&state, 0, sizeof(state));
        int r = scePadReadState(pad, &state);
        if (r < 0)
        {
            if (LOAD(pad_error) != r)
                log_line("native-pad: read=0x%08x", (unsigned)r);
            STORE(pad_error, r);
            scePadClose(pad);
            pad = -1;
            retry_at = now + 3000;
        }
        else if (state.connected)
        {
            buttons = state.buttons;
            STORE(pad_error, 0);
        }
    }
    STORE(last_buttons, (int)buttons);
    edge = buttons & ~previous;
    uint32_t direction = buttons & (UI_LEFT | UI_RIGHT | UI_UP | UI_DOWN);
    if (direction && !(edge & direction) && now - last_repeat > 160)
        edge |= direction;
    if (edge & direction)
        last_repeat = now + (previous & direction ? 0 : 240);
    previous = buttons;
    if (edge)
    {
        native_ui_input(edge);
        redraw = 1;
    }
    STORE(active_page, native_ui_page());
    if (pending >= 0)
    {
        OrbisVideoOutFlipStatus status;
        memset(&status, 0, sizeof(status));
        int r = sceVideoOutGetFlipStatus(video, &status);
        if (r < 0)
        {
            result("flip status", r);
            usable = 0;
            STORE(available, 0);
            return;
        }
        if (status.flipArg < pending)
        {
            if (now - pending_at > 2000)
            {
                STORE(video_error, -2);
                STORE(available, 0);
                usable = 0;
                log_line("native-video: flip timeout; web server remains available");
            }
            return;
        }
        pending = -1;
    }
    if (!redraw && last_draw && now - last_draw < 500)
        return;
    int back = 1 - front;
    native_ui_draw((uint32_t *)((char *)memory + back * buffer_stride));
    int r = sceVideoOutSubmitFlip(video, back, 1, next_flip);
    if (r < 0)
    {
        result("submit flip", r);
        usable = 0;
        STORE(available, 0);
        return;
    }
    pending = next_flip++;
    pending_at = now;
    front = back;
    last_draw = now;
    redraw = 0;
    __atomic_add_fetch(&frames, 1, __ATOMIC_RELAXED);
}
void native_display_stop(void)
{
    usable = 0;
    STORE(available, 0);
    if (pad >= 0)
    {
        scePadClose(pad);
        pad = -1;
    }
    /* Closing VideoOut stops access to the buffers before unmapping/freeing them. */
    if (video >= 0)
    {
        if (registered)
            sceVideoOutUnregisterBuffers(video, 0);
        int closed = sceVideoOutClose(video);
        if (closed < 0)
        {
            log_line("native-video: close failed; keeping direct memory mapped");
            return;
        }
        video = -1;
        registered = 0;
    }
    if (memory)
    {
        sceKernelMunmap(memory, memory_size);
        memory = NULL;
    }
    if (allocated)
    {
        sceKernelReleaseDirectMemory(memory_offset, memory_size);
        allocated = 0;
    }
}
#else
int native_display_init(const char *root, const char *address)
{
    (void)root;
    (void)address;
    return 0;
}
void native_display_tick(void) {}
void native_display_stop(void) {}
#endif
