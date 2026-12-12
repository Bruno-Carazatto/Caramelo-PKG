/* Test-only backend. Never linked into the PS4 artifact. */
#include "install_backend.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int started,completed,registered;
static const char *mode(void){const char *s=getenv("PS4DM_INSTALL_FAULT");return s?s:"normal";}
static void trace(const char *event)
{
 FILE *f=fopen(getenv("PS4DM_INSTALL_TRACE"),"a");assert(f);fprintf(f,"%s\n",event);fclose(f);
}
int install_backend_available(void){return 1;}
int install_backend_open(int *user){trace("open");*user=17;return !strcmp(mode(),"init")?-11:0;}
int install_backend_exists(const char *title,int *exists){assert(!strcmp(title,"TEST00001"));*exists=completed||!strcmp(mode(),"exists");return 0;}
int install_backend_register(install_params_t *p,int *task)
{
 assert(!registered && p->user_id==17 && p->entitlement==5 && !strcmp(p->type,"PS4GD") && p->size>0 && p->options==0x10000);
 trace("register");FILE *f=fopen(getenv("PS4DM_INSTALL_URL"),"w");assert(f);fprintf(f,"%s",p->url);fclose(f);
 if(!strcmp(mode(),"register"))return -12;
 registered=1;*task=77;return 0;
}
int install_backend_start(int task){assert(task==77);trace("start");started=1;return !strcmp(mode(),"start")?-13:0;}
int install_backend_progress(int task,install_progress_t *p)
{
 assert(started&&task==77);if(!strcmp(mode(),"progress"))return -14;
 p->length=p->length_total=UINT64_C(5)*1024*1024*1024;
 p->transferred=p->transferred_total=UINT64_C(4)*1024*1024*1024+42;
 if(access(getenv("PS4DM_INSTALL_FINISH"),F_OK)==0){p->transferred=p->transferred_total=p->length;completed=1;}
 return 0;
}
int install_backend_stop(int task){assert(task==77);trace("stop");return !strcmp(mode(),"stop")?-15:0;}
int install_backend_unregister(int task){assert(task==77);trace("unregister");return 0;}
void install_backend_close(void){trace("close");}
