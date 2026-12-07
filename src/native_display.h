#ifndef NATIVE_DISPLAY_H
#define NATIVE_DISPLAY_H
#include "json.h"
int native_display_init(const char *root, const char *address);
void native_display_tick(void);
void native_display_stop(void);
void native_display_json(jb_t *b);
#endif
