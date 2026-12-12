#ifndef INSTALL_PROBE_H
#define INSTALL_PROBE_H
#include "json.h"
/* Explicit diagnostics only. No register/start/uninstall operation exists here. */
void install_probe_run(void);
void install_probe_json(jb_t *out);
void install_probe_stop(void);
int install_probe_ready(void);
int install_probe_symbol(const char *module,const char *name,void *target,size_t n);
#endif
