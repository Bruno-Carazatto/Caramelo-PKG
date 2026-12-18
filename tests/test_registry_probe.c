#include "install_probe.h"
#include "install_probe_mocks.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *fault;
static int loads,inits,terms,queries;
uint32_t sceSysmoduleLoadModuleInternal(unsigned id){assert(id==ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL);loads++;return !strcmp(fault,"load")||!strcmp(fault,"already_loaded")?(uint32_t)-7:0;}
int32_t sceKernelGetModuleList(OrbisKernelModule *out,size_t cap,size_t *n){assert(cap);*n=!strcmp(fault,"load")?0:1;out[0]=1;return 0;}
int32_t sceKernelGetModuleInfo(OrbisKernelModule h,OrbisKernelModuleInfo *i){assert(h==1);snprintf(i->name,sizeof(i->name),"libSceAppInstUtil");return 0;}
int32_t sceUserServiceGetForegroundUser(int32_t *user){(void)user;assert(!"Registry query must not use BGFT/user initialization");return -1;}
static int app_init(void){inits++;return !strcmp(fault,"init")?-11:0;}
static int app_term(void){terms++;return !strcmp(fault,"term")&&terms==1?-9:0;}
static int app_exists(const char *id,int *present){queries++;if(!strcmp(fault,"query")&&!strcmp(id,"TEST00001"))return -19;*present=strcmp(id,"CRML00001")!=0;return 0;}
#define BIND(F) do{__typeof__(&F) p=&F;memcpy(address,&p,sizeof(p));return 0;}while(0)
int32_t sceKernelDlsym(int h,const char *name,void **address){
 assert(h==1);if(!strcmp(fault,"missing"))return -1;
 if(!strcmp(name,"sceAppInstUtilInitialize"))BIND(app_init);
 if(!strcmp(name,"sceAppInstUtilTerminate"))BIND(app_term);
 if(!strcmp(name,"sceAppInstUtilAppExists"))BIND(app_exists);
 assert(!"Only AppInstUtil read-only lifecycle symbols may be resolved");return -1;
}
int main(int argc,char **argv){
 assert(argc==2);fault=argv[1];const char ids[][10]={"PSDM00004","CRML00001","TEST00001"},bad[][10]={"../000001"};int present[3],errors[3],close_error;
 assert(!install_probe_query_titles(bad,1,present,errors,&close_error));assert(!loads&&!inits);
 assert(!install_probe_query_titles(ids,129,present,errors,&close_error));
 int ok=install_probe_query_titles(ids,3,present,errors,&close_error);
 if(!strcmp(fault,"load")||!strcmp(fault,"missing")||!strcmp(fault,"init"))assert(!ok && !queries && !terms);
 else{
  assert(ok && inits==1 && terms==1 && queries==3 && present[0]==1 && present[1]==0 && !errors[0] && !errors[1]);
  if(!strcmp(fault,"query"))assert(errors[2]==-19 && present[2]==-1);
  if(!strcmp(fault,"term")){
   assert(close_error==-9);assert(!install_probe_query_titles(ids,3,present,errors,&close_error));assert(inits==1 && terms==1);
   install_probe_run();assert(inits==1);install_probe_stop();assert(terms==2);
   assert(install_probe_query_titles(ids,3,present,errors,&close_error));assert(inits==2 && terms==3);
  }else assert(!close_error);
 }
 puts("registry probe: AppInstUtil-only lifecycle, validation, present/absent/errors and retained-service guard passed");return 0;
}
