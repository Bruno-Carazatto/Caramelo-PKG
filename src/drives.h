#ifndef DRIVES_H
#define DRIVES_H
#include "fs.h"
#include "drive_boot.h"
#include "drive_runtime.h"
#include "json.h"
#include <stdint.h>
#define DRIVES_COUNT 3

typedef struct
{
    char id[16], name[64], path[FS_PATH_MAX], status[32], stage[40], test[24], test_stage[40];
    int present, mounted, read_only, error, test_error;
    int path_error, view_error;
    char access_view[24];
    long long free, total;
    uint64_t device, inode;
    drive_boot_result_t boot;
    drive_runtime_info_t runtime;
} drive_info_t;

/* Fixed internal root and /mnt/ext0,/mnt/ext1. Does not create anything. */
void drives_init(const char *internal);
int drives_get(int index, drive_info_t *out);
void drives_json(jb_t *b);
/* Explicit operation only: anchored, no-follow mkdir + tiny own-file test.
 * Does not add any external path to the filesystem/download allowlist. */
int drives_verify(const char *id, char *error, size_t capacity);
#ifdef PS4DM_TEST_DRIVES
void drives_test_configure(int index, const char *path, int mounted);
void drives_test_event(const char *stage);
#endif
#endif
