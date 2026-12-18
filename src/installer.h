#ifndef INSTALLER_H
#define INSTALLER_H
#include "json.h"
void installer_init(const char *state_dir);
int installer_available(void);
int installer_prepare(int download_id,jb_t *out,char *err,size_t n);
int installer_confirm(int download_id,const char *confirmation,char *err,size_t n);
int installer_discard(const char *confirmation);
int installer_cancel(char *err,size_t n);
void installer_json(jb_t *out);
/* Nonblocking snapshot for the native rendering thread; keep last view on contention. */
int installer_try_json(jb_t *out);
int installer_cancel_if(int download_id,int task_id,char *err,size_t n);
int installer_busy(void);
/* Read-only batch; refuses busy/prepared/interrupted/previous task contexts. */
int installer_query_titles(const char titles[][10],int count,int *present,int *errors,int *term_error,char *err,size_t n);
int installer_acknowledge(void);
/* Explicit native-only review and confirmation for the fixed own fixture.
 * No title/path arguments, no HTTP mutation endpoint, never deletes the PKG. */
int installer_test_cleanup_prepare(int download_id,jb_t *out,char *err,size_t n);
int installer_test_cleanup_confirm(int download_id,const char *token,int consent,char *err,size_t n);
int installer_test_cleanup_discard(const char *token);
void installer_shutdown(void);
#endif
