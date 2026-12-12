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
#include <sys/statvfs.h>
#ifdef PS4DM_ORBIS
#include <sys/statfs.h>
#endif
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
        if(snprintf(path,capacity,"%s/caramelo-%s-%ld-%lld-%u.bin",parent,kind,(long)getpid(),now_ms(),++sequence)>=(int)capacity){errno=ENAMETOOLONG;return -1;}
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

#define QUEUE_FRESH 8
#define QUEUE_OBJECTS (64+QUEUE_FRESH)
typedef struct { int fd,used,deleted,pending; uint64_t device,inode; char file[128]; } queue_object_t;
static queue_object_t objects[2][QUEUE_OBJECTS];
static int object_count[2];
static char recovery_path[4096]="/data/ps4dm/state/queue.json";
void drive_queue_recovery_path(const char *path)
{
    /* Called only before startup/bootstrap; tests use an isolated state directory. */
    if(path && path[0]=='/' && strlen(path)<sizeof(recovery_path))snprintf(recovery_path,sizeof(recovery_path),"%s",path);
}
static int object_name(const char *s)
{
    if(!s || strncmp(s,"caramelo-queue-",14) || strlen(s)>=128)return 0;
    for(const char *p=s+14;*p;p++)if(!((*p>='0'&&*p<='9')||*p=='-'||*p=='.'||(*p>='a'&&*p<='z')))return 0;
    size_t n=strlen(s);return n>18 && !strcmp(s+n-4,".bin") && !strstr(s,"..");
}
static queue_object_t *object_find(unsigned index,const char *file,uint64_t device,uint64_t inode)
{
    if(index>1 || !object_name(file))return NULL;
    for(int i=0;i<object_count[index];i++) {
        queue_object_t *o=&objects[index][i];
        if(o->used && !strcmp(o->file,file) && o->device==device && o->inode==inode)return o;
    }
    return NULL;
}
static void queue_prepare(unsigned index,const char *path,int directory,uint64_t device)
{
    /* Recover only exact own-object names from the internal durable queue; no user path is opened.
     * Match inode/device/owner before lending an existing file to a resumed task. Never truncate here. */
    struct stat owner_stat;
    if(fstat(directory,&owner_stat)!=0)return;
    unsigned owner=(unsigned)owner_stat.st_uid;
    int meta=open(recovery_path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    struct stat st;char *json=NULL;
    if(meta>=0 && fstat(meta,&st)==0 && S_ISREG(st.st_mode) && (unsigned)st.st_uid==owner &&
       !(st.st_mode&0022) && st.st_size>0 && st.st_size<4*1024*1024) {
        json=calloc((size_t)st.st_size+1,1);
        if(json) {
            size_t got=0;while(got<(size_t)st.st_size) {
                ssize_t n=read(meta,json+got,(size_t)st.st_size-got);
                if(n<0 && errno==EINTR)continue;
                if(n<=0){free(json);json=NULL;break;}got+=(size_t)n;
            }
        }
    }
    if(meta>=0)close(meta);
    const char *p=json?json_get(json,"downloads"):NULL,*item;
    while(p && object_count[index]<64 && (p=json_next(p,&item))!=NULL) {
        char dir[4096],file[128],full[4096];
        uint64_t dev=(uint64_t)json_num(item,"external_device",0),ino=(uint64_t)json_num(item,"external_inode",0);
        if(!json_str(item,"dir",dir,sizeof(dir)) || strcmp(dir,path) ||
           !json_str(item,"external_file",file,sizeof(file)) || !object_name(file) || dev!=device || !ino)continue;
        if(object_find(index,file,dev,ino))continue;
        if(!parent_ok(path,directory,device))break;
        if(snprintf(full,sizeof(full),"%s/%s",path,file)>=(int)sizeof(full))continue;
        int pending=json_bool(item,"delete_pending",0);
        int fd=open(full,O_RDWR|O_NOFOLLOW|O_NONBLOCK);
        if(fd<0) {
            if(pending && errno==ENOENT && parent_ok(path,directory,device)) {
                queue_object_t *o=&objects[index][object_count[index]++];
                *o=(queue_object_t){.fd=-1,.used=1,.deleted=1,.device=dev,.inode=ino};
                snprintf(o->file,sizeof(o->file),"%s",file);
            }
            continue;
        }
        if(!fd_ok(fd,dev,ino) || fstat(fd,&st)!=0 || (unsigned)st.st_uid!=owner || (st.st_mode&0077) ||
           !parent_ok(path,directory,device)){close(fd);continue;}
        queue_object_t *o=&objects[index][object_count[index]++];
        *o=(queue_object_t){.fd=fd,.used=1,.pending=pending,.device=dev,.inode=ino};snprintf(o->file,sizeof(o->file),"%s",file);
        if(pending) {
            /* Fixed private own name, original owner and validated saved identity only.
             * No workers exist here. Never unlink a substituted name or a symlink. */
            struct stat diagnostic={0},named={0};int removed=0,error=0,named_fd=-1;
            const char *stage="named_open";
            /* lstat is telemetry only: PS4 contexts may refuse it even when
             * no-follow open/fstat are available. Never use following stat. */
            errno=0;int ls=lstat(full,&diagnostic),ls_error=ls<0?errno:0;
            do {
                named_fd=open(full,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
                if(named_fd<0){error=errno;break;}
                stage="named_fstat";
                if(fstat(named_fd,&named)!=0){error=errno;break;}
                stage="named_identity";
                if(!S_ISREG(named.st_mode) || (uint64_t)named.st_dev!=dev || (uint64_t)named.st_ino!=ino ||
                   (unsigned)named.st_uid!=owner || (named.st_mode&0077)) {error=ESTALE;break;}
                stage="named_links";if(named.st_nlink!=1){error=EMLINK;break;}
                stage="named_close";
                if(close(named_fd)!=0){named_fd=-1;error=errno;break;}named_fd=-1;
                stage="parent_identity";if(!parent_ok(path,directory,device)){error=ESTALE;break;}
                stage="truncate";if(ftruncate(fd,0)!=0){error=errno;break;}
                stage="sync";if(fsync(fd)!=0){error=errno;break;}
                stage="unlink";if(unlink(full)!=0){error=errno;break;}
                stage="complete";removed=1;
            } while(0);
            if(named_fd>=0)close(named_fd);
            if(removed){close(fd);o->fd=-1;o->deleted=1;}
            log_line("drive-queue: ext%u pending own-file unlink passed=%d stage=%s errno=%d lstat_result=%d lstat_errno=%d named_links=%u",
                     index,removed,stage,error,ls,ls_error,(unsigned)named.st_nlink);
        }
    }
    free(json);
    for(int i=0;i<QUEUE_FRESH && object_count[index]<QUEUE_OBJECTS;i++) {
        char full[4096];uint64_t inode=0;
        int fd=fresh(path,directory,device,"queue",full,sizeof(full),&inode);
        if(fd<0)break;
        queue_object_t *o=&objects[index][object_count[index]++];
        *o=(queue_object_t){.fd=fd,.device=device,.inode=inode};
        snprintf(o->file,sizeof(o->file),"%s",strrchr(full,'/')+1);
    }
    log_line("drive-queue: ext%u reserved/recovered objects=%d",index,object_count[index]);
}
int drive_queue_index(const char *destination)
{
    if(destination && !strcmp(destination,"/mnt/ext0/ps4dm/downloads"))return 0;
    if(destination && !strcmp(destination,"/mnt/ext1/ps4dm/downloads"))return 1;
#ifdef PS4DM_TEST_DRIVE_RUNTIME
    /* Runtime fixture paths are the same validated private destinations captured at startup. */
    for(unsigned i=0;i<2;i++)if(slots[i].info.ready) {
        char path[4096];snprintf(path,sizeof(path),"%s",slots[i].info.file);char *p=strrchr(path,'/');if(p)*p=0;
        if(destination && !strcmp(destination,path))return (int)i;
    }
#endif
    return -1;
}
int drive_queue_available(unsigned index)
{
    int count=0;pthread_mutex_lock(&lock);
    if(index<2 && slots[index].info.verified)for(int i=0;i<object_count[index];i++)if(!objects[index][i].used)count++;
    pthread_mutex_unlock(&lock);return count;
}
int drive_queue_ready(unsigned index)
{
    if(index>1)return 0;
    pthread_mutex_lock(&lock);int ready=slots[index].info.ready && slots[index].info.verified;
    pthread_mutex_unlock(&lock);return ready;
}
int drive_queue_claim(unsigned index,char *file,size_t n,uint64_t *device,uint64_t *inode)
{
    if(index>1)return 0;
    pthread_mutex_lock(&lock);int ok=0;
    if(slots[index].info.verified)for(int i=0;i<object_count[index];i++) {
        queue_object_t *o=&objects[index][i];
        if(!o->used && n>strlen(o->file) && fd_ok(o->fd,o->device,o->inode)) {
            o->used=1;snprintf(file,n,"%s",o->file);*device=o->device;*inode=o->inode;ok=1;break;
        }
    }
    pthread_mutex_unlock(&lock);return ok;
}
int drive_queue_open(unsigned index,const char *file,uint64_t device,uint64_t inode,int truncate)
{
    pthread_mutex_lock(&lock);queue_object_t *o=object_find(index,file,device,inode);int fd=-1;
    if(o && !o->pending && slots[index].info.verified && fd_ok(o->fd,device,inode)) {
        if(!truncate || ftruncate(o->fd,0)==0)fd=dup(o->fd);
    } else errno=ESTALE;
    pthread_mutex_unlock(&lock);return fd;
}
long long drive_queue_free(unsigned index)
{
    pthread_mutex_lock(&lock);long long bytes=-1;
    if(index<2)for(int i=0;i<object_count[index];i++) {
        queue_object_t *o=&objects[index][i];
        if(fd_ok(o->fd,o->device,o->inode)) {
#ifdef PS4DM_ORBIS
            struct statfs v;
            if(fstatfs(o->fd,&v)==0 && v.f_bsize>0 && v.f_bavail>=0 && (uint64_t)v.f_bavail<=0x7fffffffffffffffULL/(uint64_t)v.f_bsize)
                bytes=(long long)(v.f_bavail*(uint64_t)v.f_bsize);
#else
            struct statvfs v;
            if(fstatvfs(o->fd,&v)==0 && v.f_frsize && v.f_bavail<=0x7fffffffffffffffULL/v.f_frsize)
                bytes=(long long)(v.f_bavail*v.f_frsize);
#endif
        }
        if(bytes>=0)break;
    }
    pthread_mutex_unlock(&lock);return bytes;
}
int drive_queue_read(unsigned index,const char *file,uint64_t dev,uint64_t ino,long long off,void *buf,size_t n)
{
    if(off<0 || n>65536)return -1;
    pthread_mutex_lock(&lock);queue_object_t *o=object_find(index,file,dev,ino);int result=-1;
    if(o && !o->pending && fd_ok(o->fd,dev,ino))result=(int)pread(o->fd,buf,n,(off_t)off);
    pthread_mutex_unlock(&lock);return result;
}
int drive_queue_discard(unsigned index,const char *file,uint64_t dev,uint64_t ino)
{
    pthread_mutex_lock(&lock);queue_object_t *o=object_find(index,file,dev,ino);int ok=0;
    struct stat st;
    if(o && slots[index].info.verified && fd_ok(o->fd,dev,ino) && fstat(o->fd,&st)==0 && st.st_nlink==1) {
        o->pending=1;
        ok=ftruncate(o->fd,0)==0 && fsync(o->fd)==0 && fstat(o->fd,&st)==0 && st.st_size==0;
    }
    pthread_mutex_unlock(&lock);return ok;
}
int drive_queue_deleted(unsigned index,const char *file,uint64_t dev,uint64_t ino)
{
    pthread_mutex_lock(&lock);queue_object_t *o=object_find(index,file,dev,ino);int gone=o && o->deleted;
    pthread_mutex_unlock(&lock);return gone;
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
    queue_prepare(index,path,directory,device);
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
        for(int j=0;j<object_count[i];j++)if(objects[i][j].fd>=0)close(objects[i][j].fd);
        object_count[i]=0;
        r->probe=r->data=-1;r->info.ready=0;pthread_mutex_unlock(&lock);
    }
}
#else
void drive_queue_recovery_path(const char *p){(void)p;}
int drive_queue_index(const char *p){(void)p;return -1;}
int drive_queue_discard(unsigned i,const char *f,uint64_t d,uint64_t v){(void)i;(void)f;(void)d;(void)v;return 0;}
int drive_queue_deleted(unsigned i,const char *f,uint64_t d,uint64_t v){(void)i;(void)f;(void)d;(void)v;return 0;}
int drive_queue_ready(unsigned i){(void)i;return 0;}
int drive_queue_available(unsigned i){(void)i;return 0;}
int drive_queue_claim(unsigned i,char *f,size_t n,uint64_t *d,uint64_t *v){(void)i;(void)f;(void)n;(void)d;(void)v;return 0;}
int drive_queue_open(unsigned i,const char *f,uint64_t d,uint64_t v,int t){(void)i;(void)f;(void)d;(void)v;(void)t;return -1;}
long long drive_queue_free(unsigned i){(void)i;return -1;}
int drive_queue_read(unsigned i,const char *f,uint64_t d,uint64_t v,long long o,void *b,size_t n){(void)i;(void)f;(void)d;(void)v;(void)o;(void)b;(void)n;return -1;}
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
