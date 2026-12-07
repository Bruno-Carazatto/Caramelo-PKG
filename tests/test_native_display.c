#include "native_display.h"
#include "native_display_test_abi.h"
#include "native_ui.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int failure, unmapped, released, closed, drawn, inputs, page, submitted;
static uint32_t buttons;
static long long clock_ms = 1;
static int64_t last_flip;
static void *buffer;
void log_line(const char *fmt, ...)
{
    (void)fmt;
}
long long now_ms(void)
{
    return clock_ms;
}
int native_ui_init(const char *r, const char *a)
{
    (void)r;
    (void)a;
    return 1;
}
void native_ui_draw(uint32_t *p)
{
    assert(p == buffer || p == (uint32_t *)((char *)buffer + 0x800000));
    drawn++;
}
void native_ui_input(uint32_t b)
{
    inputs++;
    if (b & UI_R1)
        page = (page + 1) % 4;
}
int native_ui_page(void)
{
    return page;
}
int sceSysmoduleLoadModuleInternal(uint32_t m)
{
    (void)m;
    return 0;
}
int sceVideoOutOpen(int a, int b, int c, const void *d)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    return failure == 1 ? -11 : 3;
}
int sceVideoOutClose(int h)
{
    assert(h == 3);
    if (failure == 8)
        return -18;
    closed++;
    return 0;
}
int sceKernelAllocateDirectMemory(off_t a, off_t b, size_t n, size_t align, int t, off_t *o)
{
    assert(a == 0 && b > 0 && n == 0x1000000 && align == 0x200000 && t == 3);
    *o = 0x200000;
    return failure == 2 ? -12 : 0;
}
off_t sceKernelGetDirectMemorySize(void)
{
    return 0x180000000;
}
int sceKernelMapDirectMemory(void **p, size_t n, int prot, int flags, off_t o, size_t a)
{
    assert(n == 0x1000000 && prot == 0x33 && !flags && o == 0x200000 && a == 0x200000);
    if (failure == 3)
        return -13;
    *p = buffer = malloc(n);
    assert(buffer);
    return 0;
}
int sceKernelMunmap(void *p, size_t n)
{
    assert(p == buffer && closed && n == 0x1000000);
    free(buffer);
    buffer = NULL;
    unmapped++;
    return 0;
}
int sceKernelReleaseDirectMemory(off_t o, size_t n)
{
    assert(o == 0x200000 && n == 0x1000000);
    released++;
    return 0;
}
void sceVideoOutSetBufferAttribute(void *a, uint32_t format, uint32_t tiling, uint32_t aspect, uint32_t w,
                                   uint32_t h, uint32_t pitch)
{
    (void)a;
    assert(format == 0x80000000 && tiling == 1 && aspect == 0 && w == 1920 && h == 1080 && pitch == 1920);
}
int sceVideoOutRegisterBuffers(int h, int a, void *const *p, int n, const OrbisVideoOutBufferAttribute *attr)
{
    (void)attr;
    assert(h == 3 && a == 0 && n == 2 && p[0] == buffer && p[1] == (char *)buffer + 0x800000);
    return failure == 4 ? -14 : 0;
}
int sceVideoOutUnregisterBuffers(int h, int i)
{
    assert(h == 3 && i == 0);
    return 0;
}
int sceVideoOutSetFlipRate(int h, int rate)
{
    assert(h == 3 && rate == 0);
    return failure == 5 ? -15 : 0;
}
int sceVideoOutSubmitFlip(int h, int i, uint32_t type, int64_t arg)
{
    assert(h == 3 && (i == 0 || i == 1) && type == 1);
    if (failure == 6)
        return -16;
    last_flip = arg;
    submitted++;
    return 0;
}
int sceVideoOutGetFlipStatus(int h, OrbisVideoOutFlipStatus *s)
{
    assert(h == 3);
    s->flipArg = failure == 7 ? -1 : last_flip;
    return 0;
}
int sceUserServiceInitialize(void *p)
{
    assert(p);
    return 0;
}
int sceUserServiceGetInitialUser(int *id)
{
    *id = 1;
    return 0;
}
int scePadInit(void)
{
    return 0;
}
int scePadOpen(int u, int t, int i, void *p)
{
    assert(u == 1 && !t && !i && !p);
    return failure == 9 ? -19 : 4;
}
int scePadClose(int h)
{
    assert(h == 4);
    return 0;
}
int scePadReadState(int h, OrbisPadData *d)
{
    assert(h == 4);
    d->connected = 1;
    d->buttons = buttons;
    return 0;
}
static int available(void)
{
    jb_t b;
    jb_init(&b);
    native_display_json(&b);
    int on = strstr(b.buf, "\"available\":true") != NULL;
    jb_free(&b);
    return on;
}
int main(void)
{
    for (int i = 1; i <= 5; i++)
    {
        failure = i;
        closed = 0;
        assert(!native_display_init("/tmp", "http://test"));
        assert(!available());
        native_display_stop();
        assert(!buffer);
    }
    failure = 0;
    closed = 0;
    assert(native_display_init("/tmp", "http://test"));
    assert(available());
    native_display_tick();
    assert(drawn == 1 && submitted == 1);
    buttons = UI_R1;
    clock_ms += 20;
    native_display_tick();
    assert(inputs == 1 && page == 1 && drawn == 2);
    clock_ms += 20;
    native_display_tick();
    assert(inputs == 1 && drawn == 2); // held R1 must not cycle every frame
    buttons = 0;
    clock_ms += 600;
    native_display_tick();
    assert(drawn == 3);
    native_display_stop();
    assert(!available() && !buffer);
    failure = 6;
    assert(native_display_init("/tmp", "http://test"));
    native_display_tick();
    assert(!available());
    native_display_stop();
    assert(!buffer);
    failure = 7;
    assert(native_display_init("/tmp", "http://test"));
    native_display_tick();
    clock_ms += 2100;
    native_display_tick();
    assert(!available());
    native_display_stop();
    assert(!buffer);
    failure = 9;
    assert(native_display_init("/tmp", "http://test"));
    assert(available());
    native_display_tick();
    native_display_stop();
    assert(!buffer); // video survives missing pad
    // A key pressed while the last flip is pending must trigger a redraw as
    // soon as that flip completes, rather than waiting for the idle refresh.
    failure = 0;
    buttons = 0;
    assert(native_display_init("/tmp", "http://test"));
    native_display_tick();
    int drawn_before = drawn;
    failure = 7;
    buttons = UI_R1;
    clock_ms += 20;
    native_display_tick();
    assert(drawn == drawn_before);
    failure = 0;
    buttons = 0;
    clock_ms += 20;
    native_display_tick();
    assert(drawn == drawn_before + 1);
    native_display_stop();
    failure = 0;
    assert(native_display_init("/tmp", "http://test"));
    failure = 8;
    int before = unmapped;
    native_display_stop();
    assert(unmapped == before && buffer);
    failure = 0;
    native_display_stop();
    assert(!buffer);
    assert(released > 0 && unmapped > 0);
    puts("test_native_display: allocation/map/registration rollback, two buffers, pad edges, flip "
         "failure/timeout, missing controller and safe cleanup passed");
    return 0;
}
