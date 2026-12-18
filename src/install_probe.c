#include "install_probe.h"
#include "log.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stddef.h>
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static int registry_retained;
static int (*registry_term)(void);
static struct {int probed,app_module,bgft_module,app_symbols,bgft_symbols,app_called,bgft_called,app_init,app_exists,app_term,bgft_init,bgft_term,user_query,user,exists,heap_retained;} status;
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_INSTALL_PROBE)
#ifdef PS4DM_TEST_INSTALL_PROBE
#include "install_probe_mocks.h"
#else
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#endif
typedef struct {void *heap;size_t size;} init_heap_t;
_Static_assert(sizeof(init_heap_t)==16,"BGFT init ABI");
_Static_assert(sizeof(OrbisKernelModuleInfo)==0x160,"Kernel module info ABI");
static void *heap;
static int (*bgft_term)(void);
static int module_handle(const char *name)
{
    OrbisKernelModule handles[256]={0};size_t count=0;
    int result=sceKernelGetModuleList(handles,256,&count);
    if(result!=0){log_line("install-probe: module list error=0x%08x",(unsigned)result);return -1;}
    if(count>256)count=256;
    for(size_t i=0;i<count;i++) {
        OrbisKernelModuleInfo info={.size=sizeof(info)};
        if(sceKernelGetModuleInfo(handles[i],&info)!=0)continue;
        info.name[sizeof(info.name)-1]=0;
        size_t len=strlen(name);
        if(!strncmp(info.name,name,len) && (!info.name[len] || !strcmp(info.name+len,".sprx")))return (int)handles[i];
    }
    return -1;
}
static int symbol(int module,const char *name,void *target,size_t n)
{
    void *address=NULL;
    if(module<0 || n!=sizeof(address) || sceKernelDlsym(module,name,&address)!=0 || !address)return 0;
    memcpy(target,&address,n);return 1;
}
#endif
void install_probe_run(void)
{
    pthread_mutex_lock(&lock);
    if(registry_retained){pthread_mutex_unlock(&lock);return;}
    if(status.probed){pthread_mutex_unlock(&lock);return;}
    memset(&status,0,sizeof(status));status.probed=1;status.user=-1;
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_INSTALL_PROBE)
    status.app_module=(int)sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL);
    status.bgft_module=(int)sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_BGFT);
    int app=module_handle("libSceAppInstUtil"),bgft=module_handle("libSceBgft");
    int (*app_init)(void)=NULL,(*app_term)(void)=NULL,(*app_exists)(const char *,int *)=NULL;
    int (*bgft_init)(init_heap_t *)=NULL;
    status.app_symbols=symbol(app,"sceAppInstUtilInitialize",&app_init,sizeof(app_init)) &&
                       symbol(app,"sceAppInstUtilTerminate",&app_term,sizeof(app_term)) &&
                       symbol(app,"sceAppInstUtilAppExists",&app_exists,sizeof(app_exists));
    status.bgft_symbols=symbol(bgft,"sceBgftServiceIntInit",&bgft_init,sizeof(bgft_init)) &&
                        symbol(bgft,"sceBgftServiceIntTerm",&bgft_term,sizeof(bgft_term));
    status.user_query=sceUserServiceGetForegroundUser(&status.user);
    if(status.app_symbols) {
        status.app_called=1;status.app_init=app_init();
        if(!status.app_init){status.app_exists=app_exists("PSDM00004",&status.exists);status.app_term=app_term();}
    }
    if(status.bgft_symbols) {
        heap=calloc(1,1024*1024);
        if(heap) {
            init_heap_t params={heap,1024*1024};status.bgft_called=1;status.bgft_init=bgft_init(&params);
            if(!status.bgft_init) {
                status.bgft_term=bgft_term();
                if(status.bgft_term)status.heap_retained=1;
            }
            if(!status.heap_retained){free(heap);heap=NULL;}
        } else status.bgft_init=-1;
    }
    log_line("install-probe: app load=0x%08x symbols=%d init=0x%08x exists_result=0x%08x self_exists=%d term=0x%08x bgft load=0x%08x symbols=%d init=0x%08x term=0x%08x heap_retained=%d user_result=0x%08x; no install tasks registered",
             (unsigned)status.app_module,status.app_symbols,(unsigned)status.app_init,(unsigned)status.app_exists,status.exists,(unsigned)status.app_term,
             (unsigned)status.bgft_module,status.bgft_symbols,(unsigned)status.bgft_init,(unsigned)status.bgft_term,status.heap_retained,(unsigned)status.user_query);
#else
    log_line("install-probe: host mode; platform services not called");
#endif
    pthread_mutex_unlock(&lock);
}
int install_probe_query_titles(const char titles[][10],int count,int *present,int *errors,int *term_error)
{
    if(!titles || !present || !errors || !term_error || count<1 || count>128)return 0;
    *term_error=0;
    for(int i=0;i<count;i++){
        present[i]=-1;errors[i]=-1;
        if(strnlen(titles[i],10)!=9)return 0;
        for(int j=0;j<9;j++)if(j<4?(titles[i][j]<'A'||titles[i][j]>'Z'):(titles[i][j]<'0'||titles[i][j]>'9'))return 0;
    }
    pthread_mutex_lock(&lock);int ok=0;
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_INSTALL_PROBE)
    if(registry_retained || (status.app_called && !status.app_init && status.app_term))goto done;
    int load=(int)sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL);
    int module=module_handle("libSceAppInstUtil");
    if(module<0 && load){for(int i=0;i<count;i++)errors[i]=load;goto done;}
    int (*init)(void)=NULL,(*term)(void)=NULL,(*exists)(const char *,int *)=NULL;
    if(!symbol(module,"sceAppInstUtilInitialize",&init,sizeof(init)) ||
       !symbol(module,"sceAppInstUtilTerminate",&term,sizeof(term)) ||
       !symbol(module,"sceAppInstUtilAppExists",&exists,sizeof(exists)))goto done;
    int result=init();if(result){for(int i=0;i<count;i++)errors[i]=result;goto done;}
    for(int i=0;i<count;i++){int value=0;errors[i]=exists(titles[i],&value);if(!errors[i])present[i]=!!value;}
    *term_error=term();if(*term_error){registry_retained=1;registry_term=term;}
    ok=1;
done:
#else
    (void)registry_term;
#endif
    pthread_mutex_unlock(&lock);return ok;
}
void install_probe_json(jb_t *b)
{
    pthread_mutex_lock(&lock);
    jb_printf(b,"{\"phase\":\"inspection_and_service_probe\",\"install_enabled\":false,\"tasks_registered\":0,\"probed\":%s,\"platform\":\"%s\",\"app_symbols\":%s,\"bgft_symbols\":%s,\"app_init_attempted\":%s,\"bgft_init_attempted\":%s,\"app_module_result\":\"0x%08x\",\"bgft_module_result\":\"0x%08x\",\"app_init_result\":\"0x%08x\",\"app_exists_result\":\"0x%08x\",\"self_exists\":%s,\"app_term_result\":\"0x%08x\",\"bgft_init_result\":\"0x%08x\",\"bgft_term_result\":\"0x%08x\",\"user_query_result\":\"0x%08x\",\"heap_retained\":%s}",
              status.probed?"true":"false",
#ifdef PS4DM_ORBIS
              "ps4",
#else
              "host",
#endif
              status.app_symbols?"true":"false",status.bgft_symbols?"true":"false",status.app_called?"true":"false",status.bgft_called?"true":"false",(unsigned)status.app_module,(unsigned)status.bgft_module,
              (unsigned)status.app_init,(unsigned)status.app_exists,status.exists?"true":"false",(unsigned)status.app_term,(unsigned)status.bgft_init,
              (unsigned)status.bgft_term,(unsigned)status.user_query,status.heap_retained?"true":"false");
    pthread_mutex_unlock(&lock);
}
void install_probe_stop(void)
{
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_INSTALL_PROBE)
    pthread_mutex_lock(&lock);
    if(registry_retained && registry_term){int r=registry_term();if(!r){registry_retained=0;registry_term=NULL;}}
    if(heap && status.heap_retained && bgft_term) {
        int result=bgft_term();log_line("install-probe: final term=0x%08x",(unsigned)result);
        if(!result){free(heap);heap=NULL;status.heap_retained=0;}
        /* Never free memory still referenced by a service whose termination failed. */
    }
    pthread_mutex_unlock(&lock);
#endif
}

int install_probe_ready(void)
{
    pthread_mutex_lock(&lock);
    int ready=!registry_retained && status.probed && status.app_called && status.bgft_called && !status.app_init && !status.app_exists && status.exists && !status.app_term && !status.bgft_init && !status.bgft_term && !status.heap_retained;
    pthread_mutex_unlock(&lock);return ready;
}
int install_probe_symbol(const char *module,const char *name,void *target,size_t n)
{
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_INSTALL_PROBE)
    return symbol(module_handle(module),name,target,n);
#else
    (void)module;(void)name;(void)target;(void)n;return 0;
#endif
}
