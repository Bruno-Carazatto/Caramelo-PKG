#ifndef DRIVE_RUNTIME_H
#define DRIVE_RUNTIME_H
#include "json.h"
#include <stddef.h>
#include <stdint.h>
#define DRIVE_RUNTIME_LIMIT (64LL*1024*1024)
typedef struct {
    int ready,verified,busy,claimed;
    long long bytes,total;
    char state[16],file[4096],error[192];
} drive_runtime_info_t;
/* Startup only: two fresh descriptors under the already validated private dir.
 * No caller-supplied paths are accepted by runtime endpoints. */
int drive_runtime_prepare(unsigned index,const char *path,int directory,uint64_t device);
void drive_runtime_get(unsigned index,drive_runtime_info_t *out);
void drive_runtime_json(unsigned index,jb_t *out);
int drive_runtime_verify(unsigned index,char *error,size_t capacity);
int drive_runtime_start(unsigned index,const char *url,char *error,size_t capacity);
int drive_runtime_read(unsigned index,long long offset,void *buf,size_t capacity);
void drive_runtime_stop(void);
#endif
