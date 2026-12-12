#ifndef NATIVE_DISPLAY_TEST_ABI_H
#define NATIVE_DISPLAY_TEST_ABI_H
/* Host doubles for the exact subset used by native_display.c. Production uses
 * the OpenOrbis headers and linker stubs, not this test header. */
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#define ORBIS_KERNEL_PRIO_FIFO_LOWEST 767
#define ORBIS_PAD_BUTTON_CROSS 0x4000
#define ORBIS_PAD_BUTTON_L2 0x100
#define ORBIS_PAD_BUTTON_R1 0x800
#define ORBIS_PAD_PORT_TYPE_STANDARD 0
#define ORBIS_VIDEO_USER_MAIN 255
#define ORBIS_VIDEO_OUT_BUS_MAIN 0
#define ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT 0x80000022
#define ORBIS_SYSMODULE_INTERNAL_USER_SERVICE 0x80000011
#define ORBIS_SYSMODULE_INTERNAL_PAD 0x80000024
typedef struct
{
    int priority;
} OrbisUserServiceInitializeParams;
typedef struct
{
    uint32_t buttons;
    unsigned char connected;
} OrbisPadData;
typedef struct
{
    int unused;
} OrbisVideoOutBufferAttribute;
typedef struct
{
    int64_t flipArg;
} OrbisVideoOutFlipStatus;
int sceUserServiceInitialize(void *);
int sceUserServiceGetInitialUser(int *);
int scePadInit(void);
int scePadOpen(int, int, int, void *);
int scePadReadState(int, OrbisPadData *);
int scePadClose(int);
int sceSysmoduleLoadModuleInternal(uint32_t);
int sceVideoOutOpen(int, int, int, const void *);
int sceVideoOutClose(int);
int sceVideoOutSetFlipRate(int, int);
int sceVideoOutRegisterBuffers(int, int, void *const *, int, const OrbisVideoOutBufferAttribute *);
int sceVideoOutUnregisterBuffers(int, int);
int sceVideoOutSubmitFlip(int, int, uint32_t, int64_t);
int sceVideoOutGetFlipStatus(int, OrbisVideoOutFlipStatus *);
void sceVideoOutSetBufferAttribute(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
off_t sceKernelGetDirectMemorySize(void);
int sceKernelAllocateDirectMemory(off_t, off_t, size_t, size_t, int, off_t *);
int sceKernelMapDirectMemory(void **, size_t, int, int, off_t, size_t);
int sceKernelReleaseDirectMemory(off_t, size_t);
int sceKernelMunmap(void *, size_t);
#endif
