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
int installer_busy(void);
int installer_acknowledge(void);
void installer_shutdown(void);
#endif
