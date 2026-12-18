#include "apps.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static apps_entry_t entries[APPS_MAX];
static apps_root_t roots_state[APPS_ROOTS];
static int count,captured;
static const char *const roots[]={"/user/app","/mnt/ext0/user/app","/mnt/ext1/user/app"};
static int title_ok(const char *s){
    if(strlen(s)!=9)return 0;
    for(int i=0;i<9;i++)if(i<4?(s[i]<'A'||s[i]>'Z'):(s[i]<'0'||s[i]>'9'))return 0;
    return 1;
}
typedef struct {int fd,calls;size_t bytes;long long size;} reader_t;
static int read_pkg(void *context,long long offset,void *buffer,size_t n){
    reader_t *r=context;
    if(offset<0 || offset>r->size || n>(unsigned long long)(r->size-offset) || r->calls>=256 || n>131072-r->bytes)return 0;
    r->calls++;r->bytes+=n;size_t at=0;
    while(at<n){ssize_t got=pread(r->fd,(char *)buffer+at,n-at,(off_t)(offset+(long long)at));if(got<0 && errno==EINTR)continue;if(got<=0)return 0;at+=(size_t)got;}
    return (int)n;
}
static void capture(const char *const paths[APPS_ROOTS]){
    memset(entries,0,sizeof(entries));memset(roots_state,0,sizeof(roots_state));count=0;
    for(int source=0;source<APPS_ROOTS;source++){
        apps_root_t *state=&roots_state[source];DIR *dir=opendir(paths[source]);
        if(!dir){state->error=errno;continue;}state->opened=1;struct dirent *e;
        for(;;){
            errno=0;e=readdir(dir);if(!e){if(errno)state->error=errno;break;}
            if(!strcmp(e->d_name,".") || !strcmp(e->d_name,".."))continue;
            if(state->entries>=512 || count==APPS_MAX){state->limited=1;break;}
            state->entries++;
            if(!title_ok(e->d_name))continue;
            char path[4096];int len=snprintf(path,sizeof(path),"%s/%s/app.pkg",paths[source],e->d_name);
            if(len<0 || (size_t)len>=sizeof(path))continue;
            /* Roots and title directory names are fixed/validated, never UI paths.
             * Reject symlink title directories and final PKG links. */
            char title_path[4096];len=snprintf(title_path,sizeof(title_path),"%s/%s",paths[source],e->d_name);
            if(len<0 || (size_t)len>=sizeof(title_path))continue;
            int parent=open(title_path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
            if(parent<0)continue;
            struct stat pst;int parent_ok=!fstat(parent,&pst) && S_ISDIR(pst.st_mode);close(parent);if(!parent_ok)continue;
            apps_entry_t *item=&entries[count++];snprintf(item->title_id,sizeof(item->title_id),"%.9s",e->d_name);item->source=source;
            int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0){item->error=errno;continue;}
            struct stat st;int stat_result=fstat(fd,&st);if(stat_result || !S_ISREG(st.st_mode)){item->error=stat_result?errno:EINVAL;close(fd);continue;}
            reader_t r={fd,0,0,st.st_size};char error[192]="";
            item->metadata_ok=pkg_inspect(read_pkg,&r,st.st_size,&item->package,error,sizeof(error));
            if(item->metadata_ok && strcmp(item->title_id,item->package.title_id))item->metadata_ok=0;
            if(!item->metadata_ok){memset(&item->package,0,sizeof(item->package));item->error=EINVAL;}
            close(fd);
        }
        closedir(dir);
    }
    for(int i=0;i<count;i++)for(int j=i+1;j<count;j++)if(!strcmp(entries[i].title_id,entries[j].title_id))entries[i].duplicate=entries[j].duplicate=1;
    captured=1;
}
void apps_capture(void){if(!captured)capture(roots);}
int apps_count(void){return count;}
int apps_get(int i,apps_entry_t *out){if(i<0||i>=count)return 0;*out=entries[i];return 1;}
int apps_root(int i,apps_root_t *out){if(i<0||i>=APPS_ROOTS)return 0;*out=roots_state[i];return 1;}
void apps_json(jb_t *b){
    jb_printf(b,"{\"scope\":\"initial_package_inventory\",\"captured\":%s,\"system_registration_checked\":false,\"candidate_count\":%d,\"roots\":[",captured?"true":"false",count);
    for(int i=0;i<APPS_ROOTS;i++){apps_root_t *s=&roots_state[i];jb_printf(b,"%s{\"slot\":%d,\"opened\":%s,\"errno\":%d,\"entries\":%d,\"limited\":%s}",i?",":"",i,s->opened?"true":"false",s->error,s->entries,s->limited?"true":"false");}
    jb_printf(b,"],\"items\":[");
    for(int i=0;i<count;i++){apps_entry_t *e=&entries[i];jb_printf(b,"%s{\"title_id\":",i?",":"");jb_str(b,e->title_id);jb_printf(b,",\"slot\":%d,\"metadata_valid\":%s,\"errno\":%d,\"duplicate_title_id\":%s,\"registration\":\"not_checked\",\"package\":",e->source,e->metadata_ok?"true":"false",e->error,e->duplicate?"true":"false");if(e->metadata_ok)pkg_info_json(&e->package,b);else jb_printf(b,"null");jb_printf(b,"}");}
    jb_printf(b,"],\"limits\":[\"Read-only startup inventory, not proof of system registration or launch.\",\"At most128 candidates and512 entries per root; metadata read bounded to128KiB/256 calls per package.\",\"Reopen with drives connected to capture a new list. No install or removal actions.\"]}");
}
#ifdef PS4DM_TEST_APPS
void apps_test_capture(const char *const paths[APPS_ROOTS]){capture(paths);}
#endif
