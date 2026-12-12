#ifndef NATIVE_INSTALL_H
#define NATIVE_INSTALL_H
#include "pkg_info.h"
#include <stdint.h>
enum {NINSTALL_NONE,NINSTALL_REVIEW,NINSTALL_STATUS,NINSTALL_CANCEL,NINSTALL_ACK};
typedef struct {
 int view,choice,consent,review_valid,review_id,cancel_id,cancel_task;
 char confirmation[64];pkg_info_t review;
 int available,busy,download_id,task_id,system_exists,has_snapshot;
 char state[32],error[192],error_code[16],message[192];
 uint64_t bytes,total;int preparing,local_copy;
 pkg_info_t current;
} native_install_t;
void native_install_init(void);
void native_install_refresh(void);
void native_install_prepare(int download_id);
void native_install_status(void);
void native_install_input(uint32_t buttons);
const native_install_t *native_install_get(void);
#endif
