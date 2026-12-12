#include "drive_runtime.h"
#include "installer.h"
#include "web.h"
#include "dl.h"
#include "drives.h"
#include "fs.h"
#include "http.h"
#include "history.h"
#include "settings.h"
#include "catalog.h"
#include "log.h"
#include "util.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#ifdef PS4DM_TEST_WRAP_LSTAT
static char test_external[4096];
int __real_lstat(const char *,struct stat *);
int __wrap_lstat(const char *path,struct stat *entry)
{
    if(getenv("PS4DM_DENY_EXTERNAL_LSTAT") && test_external[0] && !strncmp(path,test_external,strlen(test_external)) &&
       (path[strlen(test_external)]==0 || path[strlen(test_external)]=='/')){errno=EPERM;return -1;}
    return __real_lstat(path,entry);
}
#endif
#ifdef PS4DM_TEST_CLEANUP_CONTROL
#include "path.h"
int __real_path_openat(int,const char *,int,mode_t,int *);
int __real_path_unlinkat(int,const char *);
int __wrap_path_openat(int parent,const char *name,int flags,mode_t mode,int *compat)
{
    const char *fail=getenv("PS4DM_TEST_INTERNAL_AT_ERROR");
    if(fail && !strcmp(name,"internal-cleanup.pkg")){errno=atoi(fail);return -1;}
    return __real_path_openat(parent,name,flags,mode,compat);
}
int __wrap_path_unlinkat(int parent,const char *name)
{
    const char *fail=getenv("PS4DM_TEST_INTERNAL_UNLINK_ERROR");
    if(!fail)fail=getenv("PS4DM_TEST_INTERNAL_AT_ERROR");
    if(fail && !strcmp(name,"internal-cleanup.pkg")){errno=atoi(fail);return -1;}
    return __real_path_unlinkat(parent,name);
}
/* File-command harness for typed APIs; excluded from application builds. */
static dl_cleanup_info_t expected_cleanup;
static dl_pkg_source_t *held_pkg;
static void cleanup_control(const char *prefix)
{
    char request[4096],reply[4096],body[1024],error[256]="",action[32]="";
    snprintf(request,sizeof(request),"%s.request",prefix);FILE *f=fopen(request,"r");if(!f)return;
    size_t n=fread(body,1,sizeof(body)-1,f);fclose(f);body[n]=0;unlink(request);
    json_str(body,"action",action,sizeof(action));int id=(int)json_num(body,"id",0),ok=0;
    if(!strcmp(action,"review"))ok=dl_cleanup_inspect(id,&expected_cleanup,error,sizeof(error));
    else if(!strcmp(action,"delete"))ok=dl_cleanup_delete_checked(&expected_cleanup,error,sizeof(error));
    else if(!strcmp(action,"wrong_inode")){expected_cleanup.inode++;ok=1;}
    else if(!strcmp(action,"wrong_storage")){expected_cleanup.index=-2;ok=1;}
    else if(!strcmp(action,"wrong_size")){expected_cleanup.bytes++;ok=1;}
    else if(!strcmp(action,"pin")){pkg_info_t info;held_pkg=dl_pkg_source_acquire(id,&info,error,sizeof(error));ok=held_pkg!=NULL;}
    else if(!strcmp(action,"unpin")){dl_pkg_source_release(held_pkg);held_pkg=NULL;ok=1;}
    jb_t b;jb_init(&b);jb_printf(&b,"{\"ok\":%s,\"id\":%d,\"bytes\":%lld,\"pending\":%d,\"error\":",ok?"true":"false",expected_cleanup.id,expected_cleanup.bytes,expected_cleanup.pending);jb_str(&b,error);jb_printf(&b,"}");
    snprintf(reply,sizeof(reply),"%s.reply",prefix);f=fopen(reply,"w");assert(f);assert(fwrite(b.buf,1,b.len,f)==b.len);fclose(f);jb_free(&b);
}
#endif
#ifdef PS4DM_TEST_TITLE_CONTROL
static char title_token[80];static int title_id;static long long title_clock_offset;
long long __real_now_ms(void);
long long __wrap_now_ms(void){return __real_now_ms()+title_clock_offset;}
int __real_thread_start(pthread_t *,void *(*)(void *),void *,const char *);
int __wrap_thread_start(pthread_t *t,void *(*fn)(void *),void *arg,const char *name){
 if(getenv("PS4DM_TITLE_THREAD_FAIL") && !strcmp(name,"test-title-cleanup"))return 0;
 return __real_thread_start(t,fn,arg,name);
}
static void title_control(const char *prefix)
{
 char path[4096],body[512],action[32]="",error[256]="";snprintf(path,sizeof(path),"%s.request",prefix);
 FILE *f=fopen(path,"r");if(!f)return;size_t n=fread(body,1,sizeof(body)-1,f);fclose(f);body[n]=0;unlink(path);
 json_str(body,"action",action,sizeof(action));int id=(int)json_num(body,"id",21),ok=0;jb_t out;jb_init(&out);
 if(!strcmp(action,"expire")){title_clock_offset+=300001;ok=1;}
 else if(!strcmp(action,"prepare")){ok=installer_test_cleanup_prepare(id,&out,error,sizeof(error));if(ok){title_id=id;json_str(out.buf,"confirmation",title_token,sizeof(title_token));}}
 else if(!strcmp(action,"discard"))ok=installer_test_cleanup_discard(title_token);
 else if(!strcmp(action,"confirm"))ok=installer_test_cleanup_confirm(id,json_bool(body,"wrong_token",0)?"wrong":title_token,json_bool(body,"consent",0),error,sizeof(error));
 else if(!strcmp(action,"wrong_id"))ok=installer_test_cleanup_confirm(title_id+1,title_token,1,error,sizeof(error));
 jb_free(&out);jb_init(&out);jb_printf(&out,"{\"ok\":%s,\"error\":",ok?"true":"false");jb_str(&out,error);jb_printf(&out,"}");
 snprintf(path,sizeof(path),"%s.reply",prefix);f=fopen(path,"w");assert(f);assert(fwrite(out.buf,1,out.len,f)==out.len);fclose(f);jb_free(&out);
}
#endif
int main(int argc,char **argv)
{
#if defined(PS4DM_TEST_CLEANUP_CONTROL) || defined(PS4DM_TEST_TITLE_CONTROL)
    assert(argc==5);
#else
    assert(argc==4);
#endif
    char downloads[4096],state[4096],log[4096];
#ifdef PS4DM_TEST_WRAP_LSTAT
    snprintf(test_external,sizeof(test_external),"%s",argv[3]);
#endif
    snprintf(downloads,sizeof(downloads),"%s/downloads",argv[2]);
    snprintf(state,sizeof(state),"%s/state",argv[2]);snprintf(log,sizeof(log),"%s/log.txt",argv[2]);
    assert(mkdir(downloads,0700)==0 || errno==EEXIST);assert(mkdir(state,0700)==0 || errno==EEXIST);log_init(log);assert(http_init());
    const char *roots[]={downloads};fs_set_roots(roots,1);drives_init(downloads);
    settings_init(state);catalog_init(state);history_init(state);
    char queue[8192];snprintf(queue,sizeof(queue),"%s/queue.json",state);drive_queue_recovery_path(queue);
    int fd=open(argv[3],O_RDONLY|O_DIRECTORY);struct stat st;assert(fd>=0 && fstat(fd,&st)==0);
    assert(drive_runtime_prepare(0,argv[3],fd,(uint64_t)st.st_dev));close(fd);
    fs_set_busy_check(dl_busy_path);assert(dl_init(state));installer_init(state);assert(web_init(atoi(argv[1]),log));
    while(!web_exit_requested()){
#ifdef PS4DM_TEST_CLEANUP_CONTROL
        cleanup_control(argv[4]);
#endif
#ifdef PS4DM_TEST_TITLE_CONTROL
        title_control(argv[4]);
#endif
        sleep_ms(10);
    }
#ifdef PS4DM_TEST_CLEANUP_CONTROL
    dl_pkg_source_release(held_pkg);
#endif
    web_cleanup();installer_shutdown();dl_stop();drive_runtime_stop();fs_stop();log_close();
}
