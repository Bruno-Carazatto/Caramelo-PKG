#ifndef NATIVE_CLEANUP_H
#define NATIVE_CLEANUP_H
#include "dl.h"
#include <stdint.h>
enum {NCLEAN_NONE,NCLEAN_REVIEW,NCLEAN_RESULT};
typedef struct {int view,choice,consent,valid,content_released;dl_cleanup_info_t file;char message[256];} native_cleanup_t;
void native_cleanup_init(void);
void native_cleanup_prepare(int download_id);
void native_cleanup_input(uint32_t buttons);
const native_cleanup_t *native_cleanup_get(void);
#endif
