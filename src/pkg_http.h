#ifndef PKG_HTTP_H
#define PKG_HTTP_H
#include "dl.h"
int pkg_http_start(dl_pkg_source_t *source,uint64_t size,char *url,size_t n);
void pkg_http_stop(void);
/* 1 valid range, 0 absent, -1 malformed/unsatisfiable. */
int pkg_http_range(const char *value,uint64_t size,uint64_t *start,uint64_t *end);
#endif
