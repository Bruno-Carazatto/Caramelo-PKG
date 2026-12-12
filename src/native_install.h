#ifndef NATIVE_INSTALL_H
#define NATIVE_INSTALL_H
#include "pkg_info.h"
#include <stdint.h>
enum {NINSTALL_NONE,NINSTALL_REVIEW,NINSTALL_STATUS,NINSTALL_CANCEL,NINSTALL_ACK,NINSTALL_TEST_REVIEW,NINSTALL_TEST_RESULT};
typedef struct {
 int view,choice,consent,review_valid,review_id,cancel_id,cancel_task;
 int test_id,test_valid,test_consent,test_choice,test_running,test_checked,test_present,test_called,test_journal_warning;
 char test_token[80],test_state[32],test_message[256];pkg_info_t test_review;
 char confirmation[64];pkg_info_t review;
 int cancel_transfer_stopped,title_checked,title_present;
 int available,busy,cancel_requested,status_feedback,download_id,task_id,system_exists,has_snapshot;
 char state[32],error[192],error_code[16],message[192];
 uint64_t bytes,total;int preparing,local_copy;
 pkg_info_t current;
} native_install_t;
void native_install_init(void);
void native_install_refresh(void);
void native_install_prepare(int download_id);
void native_install_status(void);
void native_install_test_cleanup_prepare(int download_id);
void native_install_input(uint32_t buttons);
const native_install_t *native_install_get(void);
#endif
