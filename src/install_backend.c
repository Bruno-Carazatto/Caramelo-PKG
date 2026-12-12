#include "install_backend.h"
#include "install_probe.h"
#include "log.h"
#include <stdlib.h>
#ifdef PS4DM_ORBIS
#include <orbis/UserService.h>
#endif
static int (*app_init)(void),(*app_term)(void),(*app_exists)(const char *,int *);
static int (*bg_init)(void *),(*bg_term)(void),(*reg_task)(install_params_t *,int *);
static int (*start_task)(int),(*progress_task)(int,install_progress_t *),(*stop_task)(int),(*unregister_task)(int);
static int app_open,bg_open;static void *heap;
int install_backend_available(void)
{
#ifdef PS4DM_ORBIS
 return 1;
#else
 return 0;
#endif
}
#define SYM(mod,fn,name) if(!install_probe_symbol(mod,name,&fn,sizeof(fn))){log_line("installer: missing %s in %s",name,mod);return -1;}
int install_backend_open(int *user)
{
 if(!install_backend_available() || heap || app_open || bg_open)return -1;
 install_probe_run();if(!install_probe_ready())return -1;
 SYM("libSceAppInstUtil",app_init,"sceAppInstUtilInitialize");
 SYM("libSceAppInstUtil",app_term,"sceAppInstUtilTerminate");
 SYM("libSceAppInstUtil",app_exists,"sceAppInstUtilAppExists");
 SYM("libSceBgft",bg_init,"sceBgftServiceIntInit");
 SYM("libSceBgft",bg_term,"sceBgftServiceIntTerm");
 SYM("libSceBgft",reg_task,"sceBgftServiceIntDownloadRegisterTask");
 SYM("libSceBgft",start_task,"sceBgftServiceDownloadStartTask");
 SYM("libSceBgft",progress_task,"sceBgftServiceDownloadGetProgress");
 SYM("libSceBgft",stop_task,"sceBgftServiceDownloadStopTask");
 SYM("libSceBgft",unregister_task,"sceBgftServiceIntDownloadUnregisterTask");
#ifdef PS4DM_ORBIS
 int r=sceUserServiceGetForegroundUser(user);if(r)return r;
#else
 (void)user;return -1;
#endif
 int result=app_init();if(result)return result;app_open=1;
 heap=calloc(1,1024*1024);if(!heap){install_backend_close();return -1;}
 struct {void *ptr;size_t bytes;} params={heap,1024*1024};
 result=bg_init(&params);if(result){free(heap);heap=NULL;install_backend_close();return result;}bg_open=1;return 0;
}
int install_backend_exists(const char *title,int *exists){return app_open?app_exists(title,exists):-1;}
int install_backend_register(install_params_t *p,int *task){return bg_open?reg_task(p,task):-1;}
int install_backend_start(int task){return bg_open?start_task(task):-1;}
int install_backend_progress(int task,install_progress_t *p){return bg_open?progress_task(task,p):-1;}
int install_backend_stop(int task){return bg_open?stop_task(task):-1;}
int install_backend_unregister(int task){return bg_open?unregister_task(task):-1;}
int install_backend_remove_test_title(void)
{
 int (*remove_test)(const char *)=NULL;
 if(!app_open || !install_probe_symbol("libSceAppInstUtil","sceAppInstUtilAppUnInstall",&remove_test,sizeof(remove_test)))return -1;
 return remove_test("CRML00003");
}
void install_backend_close(void)
{
 if(bg_open){int r=bg_term();log_line("installer: BGFT term=0x%08x",(unsigned)r);if(!r){bg_open=0;free(heap);heap=NULL;}}
 if(app_open){int r=app_term();log_line("installer: AppInst term=0x%08x",(unsigned)r);if(!r)app_open=0;}
 /* Keep heap owned by a service if termination was refused. */
}
