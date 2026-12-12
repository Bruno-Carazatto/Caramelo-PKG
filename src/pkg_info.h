#ifndef PKG_INFO_H
#define PKG_INFO_H
#include "json.h"
#include <stddef.h>
#include <stdint.h>
typedef int (*pkg_read_fn)(void *context,long long offset,void *buffer,size_t n);
typedef struct {
    char title[256],title_id[10],content_id[37],app_version[16],category[8];
    uint64_t size;
    uint32_t content_type,content_flags,system_version;
    int is_patch,is_self;
} pkg_info_t;
/* Structural inspection only; no cryptographic signature validation or install calls. */
int pkg_inspect(pkg_read_fn reader,void *context,long long file_size,pkg_info_t *info,char *error,size_t n);
void pkg_info_json(const pkg_info_t *info,jb_t *out);
#endif
