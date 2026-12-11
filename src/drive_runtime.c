#include "drive_runtime.h"
#include <stdio.h>
#include <string.h>
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_DRIVE_RUNTIME)
#include "http.h"
#include "log.h"
#include "util.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct {
    drive_runtime_info_t info;
    int probe,data,stop,joinable;
    uint64_t device,probe_inode,data_inode;
    pthread_t thread;
    http_conn_t *connection;
    char url[HTTP_URL_MAX];
} runtime_t;
static runtime_t slots[2]={{.probe=-1,.data=-1},{.probe=-1,.data=-1}};
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static unsigned sequence;
static int fd_ok(int fd,uint64_t device,uint64_t inode)
{
    struct stat st;
    if(fd<0){errno=EBADF;return 0;}
    if(fstat(fd,&st)!=0)return 0;
    if(!S_ISREG(st.st_mode) || (uint64_t)st.st_dev!=device || (uint64_t)st.st_ino!=inode){errno=ESTALE;return 0;}
    return 1;
}
static int parent_ok(const char *path,int directory,uint64_t device)
{
    int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
    struct stat a,b;
    int ok=fd>=0 && fstat(fd,&a)==0 && fstat(directory,&b)==0 && S_ISDIR(a.st_mode) &&
           S_ISDIR(b.st_mode) && (uint64_t)a.st_dev==device && a.st_dev==b.st_dev && a.st_ino==b.st_ino;
    if(fd>=0)close(fd);
    return ok;
}
static int fresh(const char *parent,int directory,uint64_t device,const char *kind,char *path,size_t capacity,uint64_t *inode)
{
    for(int i=0;i<8;i++) {
        if(!parent_ok(parent,directory,device)){errno=ESTALE;return -1;}
        if(snprintf(path,capacity,"%s/caramelo-%s-%ld-%u.bin",parent,kind,(long)getpid(),++sequence)>=(int)capacity){errno=ENAMETOOLONG;return -1;}
        int fd=open(path,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_NONBLOCK,0600);
        if(fd<0){if(errno==EEXIST)continue;return -1;}
        struct stat st;
        if(fstat(fd,&st)!=0 || !S_ISREG(st.st_mode) || (uint64_t)st.st_dev!=device ||
           !parent_ok(parent,directory,device)) {close(fd);errno=ESTALE;return -1;}
        *inode=(uint64_t)st.st_ino;
        return fd;
    }
    errno=EEXIST;return -1;
}
int drive_runtime_prepare(unsigned index,const char *path,int directory,uint64_t device)
{
    if(index>1 || !path || path[0]!='/')return 0;
#ifndef PS4DM_TEST_DRIVE_RUNTIME
    char expected[128];snprintf(expected,sizeof(expected),"/mnt/ext%u/ps4dm/downloads",index);
    if(strcmp(path,expected))return 0;
#endif
    pthread_mutex_lock(&lock);
    runtime_t *r=&slots[index];
    if(r->info.ready){pthread_mutex_unlock(&lock);return 0;}
    char probe_path[4096]="",data_path[4096]="";
    uint64_t pi=0,di=0;
    int p=fresh(path,directory,device,"probe",probe_path,sizeof(probe_path),&pi),d=-1;
    int error=p<0?errno:0;
    if(p>=0 && unlink(probe_path)!=0){error=errno;close(p);p=-1;}
    if(p>=0){d=fresh(path,directory,device,"download-runtime",data_path,sizeof(data_path),&di);if(d<0)error=errno;}
    if(p<0 || d<0) {
        if(p>=0)close(p);
        snprintf(r->info.error,sizeof(r->info.error),"Reserva do arquivo de teste falhou (errno %d).",error);
        log_line("drive-runtime: ext%u prepare failed errno=%d",index,error);
        pthread_mutex_unlock(&lock);return 0;
    }
    memset(&r->info,0,sizeof(r->info));r->probe=p;r->data=d;r->stop=r->joinable=0;
    r->device=device;r->probe_inode=pi;r->data_inode=di;
    r->info.ready=1;r->info.total=-1;snprintf(r->info.state,sizeof(r->info.state),"idle");
    snprintf(r->info.file,sizeof(r->info.file),"%s",data_path);
    log_line("drive-runtime: ext%u descriptors reserved device=%llu",index,(unsigned long long)device);
    pthread_mutex_unlock(&lock);return 1;
}
void drive_runtime_get(unsigned index,drive_runtime_info_t *out)
{
    memset(out,0,sizeof(*out));snprintf(out->state,sizeof(out->state),"idle");
    pthread_mutex_lock(&lock);if(index<2)*out=slots[index].info;pthread_mutex_unlock(&lock);
    if(!out->state[0])snprintf(out->state,sizeof(out->state),"idle");
}
int drive_runtime_verify(unsigned index,char *error,size_t capacity)
{
    if(index>1){snprintf(error,capacity,"HD invalido.");return 0;}
    pthread_mutex_lock(&lock);runtime_t *r=&slots[index];
    const char expected[]="Caramelo PKG: escrita durante uso pelo descritor reservado.\n";
    char actual[sizeof(expected)]={0};int ok=0,e=0;
    if(!r->info.ready)e=ENXIO;
    else if(!fd_ok(r->probe,r->device,r->probe_inode))e=errno;
    else {
        ssize_t n=pwrite(r->probe,expected,sizeof(expected)-1,0);
        if(n!=(ssize_t)sizeof(expected)-1)e=n<0?errno:EIO;
        else if(fsync(r->probe)!=0)e=errno;
        else if(pread(r->probe,actual,sizeof(expected)-1,0)!=(ssize_t)sizeof(expected)-1 || memcmp(actual,expected,sizeof(expected)-1))e=EIO;
        else ok=1;
    }
    r->info.verified=ok;
    if(!ok)snprintf(error,capacity,"Teste de escrita em uso falhou (errno %d).",e);
    log_line("drive-runtime: ext%u write-read-sync passed=%d errno=%d",index,ok,e);
    pthread_mutex_unlock(&lock);return ok;
}
static int stopped(runtime_t *r)
{
    pthread_mutex_lock(&lock);int stop=r->stop;pthread_mutex_unlock(&lock);return stop;
}
static void *download(void *arg)
{
    runtime_t *r=arg;http_info_t info={0};char final[HTTP_URL_MAX],error[192]="";
    http_conn_t *c=http_get(r->url,-1,-1,0,NULL,r->url,&info,final,sizeof(final));
    unsigned char *buffer=NULL;long long used=0;int ok=0;
    pthread_mutex_lock(&lock);r->connection=c;r->info.total=info.length;pthread_mutex_unlock(&lock);
    if(!c){snprintf(error,sizeof(error),"%s",info.error[0]?info.error:"Falha HTTP.");goto done;}
    if(info.status!=200 || info.page){snprintf(error,sizeof(error),"A resposta nao e um arquivo completo HTTP 200.");goto done;}
    if(info.length>DRIVE_RUNTIME_LIMIT){snprintf(error,sizeof(error),"Teste limitado a 64 MiB.");goto done;}
    buffer=malloc(65536);if(!buffer){snprintf(error,sizeof(error),"Sem memoria para o teste.");goto done;}
    while(!stopped(r)) {
        int n=http_read(c,buffer,65536);
        if(n<0){snprintf(error,sizeof(error),"Falha na leitura HTTP.");goto done;}
        if(!n)break;
        if(!used && http_looks_like_page((const char *)buffer,(size_t)n)){snprintf(error,sizeof(error),"O link retornou uma pagina web.");goto done;}
        if(used+n>DRIVE_RUNTIME_LIMIT){snprintf(error,sizeof(error),"Teste limitado a 64 MiB.");goto done;}
        if(!fd_ok(r->data,r->device,r->data_inode)){snprintf(error,sizeof(error),"Descritor do HD indisponivel (errno %d).",errno);goto done;}
        int written=0;
        while(written<n) {
            ssize_t k=pwrite(r->data,buffer+written,(size_t)(n-written),(off_t)(used+written));
            if(k<0 && errno==EINTR)continue;
            if(k<=0){snprintf(error,sizeof(error),"Escrita no HD falhou (errno %d).",k<0?errno:EIO);goto done;}
            written+=(int)k;
        }
        used+=n;pthread_mutex_lock(&lock);r->info.bytes=used;pthread_mutex_unlock(&lock);
    }
    if(stopped(r)){snprintf(error,sizeof(error),"Teste interrompido ao encerrar.");goto done;}
    if(info.length>=0 && used!=info.length){snprintf(error,sizeof(error),"Resposta HTTP incompleta.");goto done;}
    if(fsync(r->data)!=0){snprintf(error,sizeof(error),"Sincronizacao no HD falhou (errno %d).",errno);goto done;}
    ok=1;
done:
    free(buffer);
    pthread_mutex_lock(&lock);r->connection=NULL;pthread_mutex_unlock(&lock);
    if(c)http_close(c);
    pthread_mutex_lock(&lock);r->info.busy=0;r->info.bytes=used;
    snprintf(r->info.state,sizeof(r->info.state),"%s",ok?"done":"failed");
    snprintf(r->info.error,sizeof(r->info.error),"%s",error);
    log_line("drive-runtime: download complete=%d bytes=%lld",ok,used);
    pthread_mutex_unlock(&lock);return NULL;
}
int drive_runtime_start(unsigned index,const char *url,char *error,size_t capacity)
{
    if(index>1 || !url || strlen(url)>=HTTP_URL_MAX ||
       (strncasecmp(url,"http://",7)&&strncasecmp(url,"https://",8))) {snprintf(error,capacity,"URL HTTP/HTTPS invalida.");return 0;}
    for(const unsigned char *p=(const unsigned char *)url;*p;p++)if(*p<32 || *p==127){snprintf(error,capacity,"URL invalida.");return 0;}
    const char *authority=strstr(url,"://")+3;
    if(memchr(authority,'@',strcspn(authority,"/?#"))){snprintf(error,capacity,"Use um link sem credenciais na URL.");return 0;}
    pthread_mutex_lock(&lock);runtime_t *r=&slots[index];
    if(!r->info.ready || !r->info.verified || r->info.claimed || !fd_ok(r->data,r->device,r->data_inode)) {
        snprintf(error,capacity,"Verifique a escrita; permitido um download de teste por abertura.");pthread_mutex_unlock(&lock);return 0;
    }
    r->info.claimed=r->info.busy=1;r->info.bytes=0;r->info.total=-1;r->info.error[0]=0;
    snprintf(r->info.state,sizeof(r->info.state),"running");snprintf(r->url,sizeof(r->url),"%s",url);
    if(!thread_start(&r->thread,download,r,"hd-download")) {
        r->info.claimed=r->info.busy=0;snprintf(r->info.state,sizeof(r->info.state),"idle");
        snprintf(error,capacity,"Falha ao iniciar o teste.");pthread_mutex_unlock(&lock);return 0;
    }
    r->joinable=1;pthread_mutex_unlock(&lock);return 1;
}
int drive_runtime_read(unsigned index,long long offset,void *buf,size_t capacity)
{
    if(index>1 || offset<0 || capacity>65536)return -1;
    pthread_mutex_lock(&lock);runtime_t *r=&slots[index];int n=-1;
    if(r->info.ready && !r->info.busy && !strcmp(r->info.state,"done") && offset<=r->info.bytes && fd_ok(r->data,r->device,r->data_inode)) {
        if((long long)capacity>r->info.bytes-offset)capacity=(size_t)(r->info.bytes-offset);
        n=(int)pread(r->data,buf,capacity,(off_t)offset);
    }
    pthread_mutex_unlock(&lock);return n;
}
void drive_runtime_stop(void)
{
    for(unsigned i=0;i<2;i++) {
        runtime_t *r=&slots[i];pthread_mutex_lock(&lock);r->stop=1;
        if(r->connection)http_abort(r->connection);
        int join=r->joinable;pthread_t th=r->thread;pthread_mutex_unlock(&lock);
        if(join)pthread_join(th,NULL);
        pthread_mutex_lock(&lock);r->joinable=0;
        if(r->probe>=0)close(r->probe);
        if(r->data>=0)close(r->data);
        r->probe=r->data=-1;r->info.ready=0;pthread_mutex_unlock(&lock);
    }
}
#else
int drive_runtime_prepare(unsigned i,const char *p,int d,uint64_t v){(void)i;(void)p;(void)d;(void)v;return 0;}
void drive_runtime_get(unsigned i,drive_runtime_info_t *o){(void)i;memset(o,0,sizeof(*o));snprintf(o->state,sizeof(o->state),"idle");}
int drive_runtime_verify(unsigned i,char *e,size_t n){(void)i;snprintf(e,n,"Descritor externo nao preparado.");return 0;}
int drive_runtime_start(unsigned i,const char *u,char *e,size_t n){(void)i;(void)u;snprintf(e,n,"Descritor externo nao preparado.");return 0;}
int drive_runtime_read(unsigned i,long long o,void *b,size_t n){(void)i;(void)o;(void)b;(void)n;return -1;}
void drive_runtime_stop(void){}
#endif
void drive_runtime_json(unsigned index,jb_t *b)
{
    drive_runtime_info_t r;drive_runtime_get(index,&r);
    jb_printf(b,"{\"ready\":%s,\"write_test\":\"%s\",\"busy\":%s,\"claimed\":%s,\"bytes\":%lld,\"total\":%lld,\"max_bytes\":%lld,\"download_state\":",
              r.ready?"true":"false",r.verified?"passed":"not_passed",r.busy?"true":"false",r.claimed?"true":"false",r.bytes,r.total,DRIVE_RUNTIME_LIMIT);
    jb_str(b,r.state);jb_printf(b,",\"file\":");jb_str(b,r.file);jb_printf(b,",\"error\":");jb_str(b,r.error);jb_printf(b,"}");
}
