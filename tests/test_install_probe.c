#include "install_probe.h"
#include "install_probe_mocks.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *fault;
static int app_calls,bgft_calls,app_terms,bgft_terms;
uint32_t sceSysmoduleLoadModuleInternal(unsigned id){assert(id==ORBIS_SYSMODULE_INTERNAL_BGFT || id==ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL);return 0;}
int32_t sceKernelGetModuleList(OrbisKernelModule *list,size_t count,size_t *n){assert(count>=2);list[0]=1;list[1]=2;*n=2;return 0;}
int32_t sceKernelGetModuleInfo(OrbisKernelModule h,OrbisKernelModuleInfo *i){assert(i->size==sizeof(*i));snprintf(i->name,sizeof(i->name),"%s",h==1?"libSceAppInstUtil":"libSceBgft.sprx");return 0;}
static int app_init(void){app_calls++;return !strcmp(fault,"app-init-fail")?-5:0;}
static int app_term(void){app_terms++;return 0;}
static int app_exists(const char *id,int *exists){assert(!strcmp(id,"PSDM00004"));*exists=1;return 0;}
typedef struct {void *heap;size_t size;} init_t;
static int bgft_init(init_t *p){assert(p->heap && p->size==1024*1024);bgft_calls++;return !strcmp(fault,"bgft-init-fail")?-7:0;}
static int bgft_term(void){bgft_terms++;return !strcmp(fault,"bgft-term-fail")&&bgft_terms==1?-9:0;}
int32_t sceUserServiceGetForegroundUser(int32_t *id){*id=17;return 0;}
#define BIND(F) do {__typeof__(&F) function=&F;memcpy(address,&function,sizeof(function));return 0;}while(0)
int32_t sceKernelDlsym(int h,const char *name,void **address)
{
    if(h==1) {
        if(!strcmp(fault,"missing-app-symbol"))return -1;
        if(!strcmp(name,"sceAppInstUtilInitialize"))BIND(app_init);
        if(!strcmp(name,"sceAppInstUtilTerminate"))BIND(app_term);
        if(!strcmp(name,"sceAppInstUtilAppExists"))BIND(app_exists);
    }
    if(h==2) {
        if(!strcmp(name,"sceBgftServiceIntInit"))BIND(bgft_init);
        if(!strcmp(name,"sceBgftServiceIntTerm"))BIND(bgft_term);
    }
    return -1;
}
int main(int argc,char **argv)
{
    assert(argc==2);fault=argv[1];jb_t b;jb_init(&b);install_probe_json(&b);assert(!json_bool(b.buf,"probed",1));jb_free(&b);
    assert(!app_calls && !bgft_calls);
    install_probe_run();jb_init(&b);install_probe_json(&b);
    assert(json_num(b.buf,"tasks_registered",-1)==0 && !json_bool(b.buf,"install_enabled",1));
    assert(json_bool(b.buf,"app_symbols",0)==(strcmp(fault,"missing-app-symbol")!=0));
    assert(app_calls==(!strcmp(fault,"missing-app-symbol")?0:1));
    assert(app_terms==(!strcmp(fault,"missing-app-symbol")||!strcmp(fault,"app-init-fail")?0:1));
    assert(bgft_calls==1 && bgft_terms==(!strcmp(fault,"bgft-init-fail")?0:1));
    assert(json_bool(b.buf,"heap_retained",0)==!strcmp(fault,"bgft-term-fail"));jb_free(&b);
    install_probe_run();assert(bgft_calls==1);install_probe_stop();
    if(!strcmp(fault,"bgft-term-fail"))assert(bgft_terms==2);
    jb_init(&b);install_probe_json(&b);assert(!json_bool(b.buf,"heap_retained",1));jb_free(&b);
    puts("install probe explicit/no-task lifecycle passed");return 0;
}
