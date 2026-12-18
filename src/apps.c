#include "apps.h"
#include "installer.h"
#include "util.h"
#include "log.h"
#include <pthread.h>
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
static pthread_mutex_t query_lock=PTHREAD_MUTEX_INITIALIZER;
static apps_query_t query={.state="idle"};
static pthread_t query_thread;
static int query_started;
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
int apps_get(int i,apps_entry_t *out){if(i<0||i>=count)return 0;pthread_mutex_lock(&query_lock);*out=entries[i];pthread_mutex_unlock(&query_lock);return 1;}
int apps_root(int i,apps_root_t *out){if(i<0||i>=APPS_ROOTS)return 0;*out=roots_state[i];return 1;}
void apps_query_snapshot(apps_query_t *out){pthread_mutex_lock(&query_lock);*out=query;pthread_mutex_unlock(&query_lock);}
int apps_snapshot(apps_entry_t *out,int capacity,apps_query_t *summary)
{
    if(!out || !summary || capacity<APPS_MAX)return -1;
    pthread_mutex_lock(&query_lock);
    int n=count;memcpy(out,entries,(size_t)n*sizeof(*out));*summary=query;
    pthread_mutex_unlock(&query_lock);return n;
}
static void *query_run(void *unused)
{
    (void)unused;char ids[APPS_MAX][10];int map[APPS_MAX],present[APPS_MAX],errors[APPS_MAX],unique=0;
    for(int i=0;i<count;i++){
        int at=0;while(at<unique && strcmp(ids[at],entries[i].title_id))at++;
        if(at==unique){memcpy(ids[unique],entries[i].title_id,sizeof(ids[unique]));unique++;}
        map[i]=at;
    }
    for(int i=0;i<unique;i++){present[i]=-1;errors[i]=-1;}
    char error[192]="";int term_error=0;
    int ok=installer_query_titles((const char (*)[10])ids,unique,present,errors,&term_error,error,sizeof(error));
    pthread_mutex_lock(&query_lock);query.unique=unique;query.term_error=term_error;
    for(int i=0;i<count;i++){
        apps_entry_t *e=&entries[i];int at=map[i];e->registration_checked=ok && !errors[at] && present[at]>=0;
        e->registered=e->registration_checked && !!present[at];e->registration_error=e->registration_checked?0:errors[at];
        if(e->registration_checked){query.checked++;if(e->registered)query.recognized++;else query.absent++;}else query.errors++;
    }
    snprintf(query.state,sizeof(query.state),"%s",!ok?"failed":query.errors||term_error?"partial":"done");
    snprintf(query.message,sizeof(query.message),"%s",!ok?(error[0]?error:"Consulta indisponivel."):term_error?"Consulta terminou; encerramento do servico falhou. Reabra o Caramelo.":"Registro consultado. Nao comprova integridade, licenca ou abertura.");
    query.busy=0;log_line("apps-registry: query finished state=%s checked=%d recognized=%d absent=%d errors=%d term=0x%08x",query.state,query.checked,query.recognized,query.absent,query.errors,(unsigned)term_error);
    pthread_mutex_unlock(&query_lock);return NULL;
}
int apps_query_start(char *err,size_t n)
{
    pthread_mutex_lock(&query_lock);
    if(query.busy){snprintf(err,n,"Consulta ja em andamento.");pthread_mutex_unlock(&query_lock);return 0;}
    if(!captured || !count){snprintf(err,n,"Nenhum candidato capturado para consultar.");pthread_mutex_unlock(&query_lock);return 0;}
    if(query_started){pthread_join(query_thread,NULL);query_started=0;}
    memset(&query,0,sizeof(query));query.busy=1;query.total=count;snprintf(query.state,sizeof(query.state),"running");
    snprintf(query.message,sizeof(query.message),"Consultando registro do PS4; nenhum aplicativo sera alterado.");
    for(int i=0;i<count;i++)entries[i].registration_checked=entries[i].registered=entries[i].registration_error=0;
    if(!thread_start(&query_thread,query_run,NULL,"apps registry")){
        query.busy=0;snprintf(query.state,sizeof(query.state),"failed");snprintf(query.message,sizeof(query.message),"Nao foi possivel iniciar a consulta.");snprintf(err,n,"%s",query.message);pthread_mutex_unlock(&query_lock);return 0;
    }
    query_started=1;log_line("apps-registry: query requested count=%d",count);pthread_mutex_unlock(&query_lock);return 1;
}
void apps_query_stop(void)
{
    pthread_mutex_lock(&query_lock);int join=query_started;pthread_t thread=query_thread;pthread_mutex_unlock(&query_lock);
    if(join)pthread_join(thread,NULL);
    pthread_mutex_lock(&query_lock);query_started=0;pthread_mutex_unlock(&query_lock);
}
void apps_json(jb_t *b){
    pthread_mutex_lock(&query_lock);
    jb_printf(b,"{\"scope\":\"initial_package_inventory\",\"captured\":%s,\"system_registration_checked\":%s,\"candidate_count\":%d,\"registration_query\":{\"state\":",captured?"true":"false",!query.busy && query.checked==count && count>0 && !query.term_error?"true":"false",count);
    jb_str(b,query.state);jb_printf(b,",\"busy\":%s,\"total\":%d,\"unique_titles\":%d,\"checked\":%d,\"recognized\":%d,\"absent\":%d,\"errors\":%d,\"termination_error\":\"0x%08x\",\"message\":",query.busy?"true":"false",query.total,query.unique,query.checked,query.recognized,query.absent,query.errors,(unsigned)query.term_error);jb_str(b,query.message);jb_printf(b,"},\"roots\":[");
    for(int i=0;i<APPS_ROOTS;i++){apps_root_t *s=&roots_state[i];jb_printf(b,"%s{\"slot\":%d,\"opened\":%s,\"errno\":%d,\"entries\":%d,\"limited\":%s}",i?",":"",i,s->opened?"true":"false",s->error,s->entries,s->limited?"true":"false");}
    jb_printf(b,"],\"items\":[");
    for(int i=0;i<count;i++){apps_entry_t *e=&entries[i];jb_printf(b,"%s{\"title_id\":",i?",":"");jb_str(b,e->title_id);jb_printf(b,",\"slot\":%d,\"metadata_valid\":%s,\"errno\":%d,\"duplicate_title_id\":%s,\"registration\":\"%s\",\"registration_error\":\"0x%08x\",\"package\":",e->source,e->metadata_ok?"true":"false",e->error,e->duplicate?"true":"false",e->registration_checked?(e->registered?"recognized":"not_recognized"):e->registration_error?"query_error":"not_checked",(unsigned)e->registration_error);if(e->metadata_ok)pkg_info_json(&e->package,b);else jb_printf(b,"null");jb_printf(b,"}");}
    jb_printf(b,"],\"limits\":[\"Read-only startup inventory, not proof of system registration or launch.\",\"At most128 candidates and512 entries per root; metadata read bounded to128KiB/256 calls per package.\",\"Reopen with drives connected to capture a new list. Registry checks require explicit request; no install/removal actions.\"]}");
    pthread_mutex_unlock(&query_lock);
}
#ifdef PS4DM_TEST_APPS
void apps_test_capture(const char *const paths[APPS_ROOTS]){capture(paths);}
#endif
