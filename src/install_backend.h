#ifndef INSTALL_BACKEND_H
#define INSTALL_BACKEND_H
#include <stdint.h>
#include <stddef.h>
/* LP64 ABI facts checked against the original BGFT header; avoid SDK's 32-bit counters. */
typedef struct {
 int32_t user_id,entitlement;
 const char *id,*url,*extra_url,*name,*icon,*sku;
 uint32_t options;
 const char *scenario,*release,*type,*subtype;
 uint64_t size;
} install_params_t;
typedef struct {
 uint32_t bits;int32_t error;
 uint64_t length,transferred,length_total,transferred_total;
 uint32_t index,count,remaining,remaining_total;
 int32_t preparing,local_copy;
} install_progress_t;
_Static_assert(sizeof(install_params_t)==104,"BGFT params LP64 size");
_Static_assert(offsetof(install_params_t,size)==96,"BGFT package size offset");
_Static_assert(offsetof(install_params_t,scenario)==64,"BGFT pointer alignment");
_Static_assert(sizeof(install_progress_t)==64,"BGFT progress LP64 size");
_Static_assert(offsetof(install_progress_t,transferred)==16,"BGFT transfer offset");
int install_backend_available(void);
int install_backend_open(int *user);
int install_backend_exists(const char *title,int *exists);
int install_backend_register(install_params_t *params,int *task);
int install_backend_start(int task);
int install_backend_progress(int task,install_progress_t *progress);
int install_backend_stop(int task);
int install_backend_unregister(int task);
/* No caller-supplied title: restricted to our cancellation fixture CRML00003. */
int install_backend_remove_test_title(void);
void install_backend_close(void);
#endif
