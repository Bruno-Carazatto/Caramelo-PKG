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
/* Startup only: probe/test descriptors plus managed queue objects under the validated private dir.
 * No caller-supplied paths are accepted by runtime endpoints. */
int drive_runtime_prepare(unsigned index,const char *path,int directory,uint64_t device);
void drive_runtime_get(unsigned index,drive_runtime_info_t *out);
void drive_runtime_json(unsigned index,jb_t *out);
int drive_runtime_verify(unsigned index,char *error,size_t capacity);
int drive_runtime_start(unsigned index,const char *url,char *error,size_t capacity);
int drive_runtime_read(unsigned index,long long offset,void *buf,size_t capacity);
void drive_runtime_stop(void);
/* Managed queue objects. Physical names stay stable; requested names remain queue metadata.
 * Fresh descriptors are reserved before workers. Completed objects are never recycled. */
int drive_queue_index(const char *destination);
int drive_queue_ready(unsigned index);
int drive_queue_available(unsigned index);
/* Completed own object only: release content now, unlink under validated bootstrap next opening. */
int drive_queue_discard(unsigned index,const char *file,uint64_t device,uint64_t inode);
int drive_queue_deleted(unsigned index,const char *file,uint64_t device,uint64_t inode);
int drive_queue_claim(unsigned index,char *file,size_t n,uint64_t *device,uint64_t *inode);
int drive_queue_open(unsigned index,const char *file,uint64_t device,uint64_t inode,int truncate);
long long drive_queue_free(unsigned index);
int drive_queue_read(unsigned index,const char *file,uint64_t device,uint64_t inode,long long off,void *buf,size_t n);
void drive_queue_recovery_path(const char *path); /* startup only, internal queue.json */
#endif
