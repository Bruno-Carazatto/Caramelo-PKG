#ifndef INSTALL_PROBE_MOCKS_H
#define INSTALL_PROBE_MOCKS_H
#include <stdint.h>
#include <stddef.h>
typedef uint32_t OrbisKernelModule;
typedef struct {void *address;uint32_t size;int32_t prot;} test_segment;
typedef struct {size_t size;char name[256];test_segment segments[4];uint32_t count;uint8_t fingerprint[20];} OrbisKernelModuleInfo;
enum {ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL=0x80000014u,ORBIS_SYSMODULE_INTERNAL_BGFT=0x8000002au};
uint32_t sceSysmoduleLoadModuleInternal(unsigned id);
int32_t sceKernelGetModuleList(OrbisKernelModule *list,size_t count,size_t *available);
int32_t sceKernelGetModuleInfo(OrbisKernelModule handle,OrbisKernelModuleInfo *info);
int32_t sceKernelDlsym(int handle,const char *name,void **address);
int32_t sceUserServiceGetForegroundUser(int32_t *user);
#endif
