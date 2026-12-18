#include "folder_fixture.h"
#include <string.h>
#if defined(PS4DM_FOLDER_NAV_FIXTURE)
#include "fs.h"
#include "log.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct {int attempted,passed,error,dirs_created,files_created,files_checked;char stage[40];} result_t;
static result_t results[2];
typedef struct {char path[FS_PATH_MAX];int fd;struct stat identity;} directory_t;
typedef struct {directory_t directories[5];int count;uid_t owner;dev_t device;result_t *result;} scope_t;
static const char marker[]="Caramelo PKG folder-navigation fixture b56 / 8c2f / v1\n";
static const char readme[]="Caramelo PKG - teste de navegacao em pastas.\nSomente arquivos proprios de teste. Nao e um PKG.\n";
static const char first[]="Caramelo PKG: arquivo na primeira pasta.\n";
static const char second[]="Caramelo PKG: arquivo na segunda pasta.\n";
static int identity(const struct stat *a,const struct stat *b){return a->st_dev==b->st_dev && a->st_ino==b->st_ino && S_ISDIR(a->st_mode) && S_ISDIR(b->st_mode);}
static int valid(scope_t *s)
{
    for(int i=0;i<s->count;i++){
        int fd=open(s->directories[i].path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);struct stat st;
        int ok=fd>=0 && fstat(fd,&st)==0 && identity(&st,&s->directories[i].identity);
        if(fd>=0)close(fd);
        if(!ok){errno=ESTALE;return 0;}
    }
    return 1;
}
static int directory(scope_t *s,const char *path,int create)
{
    if(s->count>=5 || strlen(path)>=FS_PATH_MAX){errno=ENAMETOOLONG;return 0;}
    if(s->count && !valid(s))return 0;
    int created=0;
    if(create){if(mkdir(path,0700)==0){created=1;s->result->dirs_created++;}else if(errno!=EEXIST)return 0;}
    directory_t *d=&s->directories[s->count];d->fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
    if(d->fd<0)return 0;
    if(fstat(d->fd,&d->identity)!=0){int e=errno;close(d->fd);errno=e;return 0;}
    if(!S_ISDIR(d->identity.st_mode) || (s->count && (d->identity.st_dev!=s->device || d->identity.st_uid!=s->owner || (d->identity.st_mode&0077)))){close(d->fd);errno=EACCES;return 0;}
    if(!s->count){s->device=d->identity.st_dev;s->owner=d->identity.st_uid;}
    snprintf(d->path,sizeof(d->path),"%s",path);s->count++;
    return created?2:1;
}
static int ordinary(const struct stat *st,const scope_t *s)
{
    return S_ISREG(st->st_mode) && st->st_dev==s->device && st->st_uid==s->owner && !(st->st_mode&0077) && st->st_nlink==1;
}
static int file(scope_t *s,const char *path,const char *payload,int allow_create)
{
    if(!valid(s))return 0;
    size_t bytes=strlen(payload);int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);struct stat created={0};int was_created=0;
    if(fd<0 && errno==ENOENT && allow_create){
        if(!valid(s))return 0;
        fd=open(path,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_NONBLOCK,0600);
        if(fd<0)return 0;
        s->result->files_created++;was_created=1;
        if(fstat(fd,&created)!=0 || !ordinary(&created,s)){close(fd);errno=EACCES;return 0;}
        size_t used=0;
        while(used<bytes){ssize_t n=write(fd,payload+used,bytes-used);if(n<0 && errno==EINTR)continue;if(n<=0){int e=n<0?errno:EIO;close(fd);errno=e;return 0;}used+=(size_t)n;}
        if(fsync(fd)!=0){int e=errno;close(fd);errno=e;return 0;}
        if(close(fd)!=0)return 0;
        if(!valid(s))return 0;
        fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    }
    if(fd<0)return 0;
    struct stat st;
    if(fstat(fd,&st)!=0 || !ordinary(&st,s) || st.st_size!=(off_t)bytes || (was_created && (st.st_dev!=created.st_dev || st.st_ino!=created.st_ino))){close(fd);errno=ESTALE;return 0;}
    char buffer[256];size_t used=0;
    if(bytes>=sizeof(buffer)){close(fd);errno=EOVERFLOW;return 0;}
    while(used<bytes){ssize_t n=read(fd,buffer+used,bytes-used);if(n<0 && errno==EINTR)continue;if(n<=0){int e=n<0?errno:EIO;close(fd);errno=e;return 0;}used+=(size_t)n;}
    if(memcmp(buffer,payload,bytes)){close(fd);errno=EBADMSG;return 0;}
    if(close(fd)!=0 || !valid(s))return 0;
    s->result->files_checked++;return 1;
}
static int path(char *out,size_t n,const char *base,const char *suffix){if(snprintf(out,n,"%s/%s",base,suffix)>=(int)n){errno=ENAMETOOLONG;return 0;}return 1;}
static void prepare(int slot,const char *downloads)
{
    if(slot<0 || slot>1 || results[slot].attempted)return;
    result_t *r=&results[slot];r->attempted=1;scope_t s={.result=r};char root[FS_PATH_MAX],target[FS_PATH_MAX];const char *stage="parent";
    if(!downloads || downloads[0]!='/' || !directory(&s,downloads,0))goto done;
    stage="root";if(!path(root,sizeof(root),downloads,FOLDER_FIXTURE_NAME))goto done;
    int root_state=directory(&s,root,1);if(!root_state)goto done;
    stage="marker";if(!path(target,sizeof(target),root,".caramelo-fixture") || !file(&s,target,marker,root_state==2))goto done;
    /* Existing tree must carry the exact own marker before adding any missing children. */
    stage="first_directory";if(!path(target,sizeof(target),root,"01-Pasta") || !directory(&s,target,1))goto done;
    stage="nested_directory";if(!path(target,sizeof(target),root,"01-Pasta/02-Subpasta") || !directory(&s,target,1))goto done;
    stage="empty_directory";if(!path(target,sizeof(target),root,"03-Vazia") || !directory(&s,target,1))goto done;
    stage="readme";if(!path(target,sizeof(target),root,"LEIA-ME.txt") || !file(&s,target,readme,1))goto done;
    stage="first_file";if(!path(target,sizeof(target),root,"01-Pasta/arquivo.txt") || !file(&s,target,first,1))goto done;
    stage="nested_file";if(!path(target,sizeof(target),root,"01-Pasta/02-Subpasta/detalhes.txt") || !file(&s,target,second,1))goto done;
    r->passed=1;
done:
    r->error=r->passed?0:errno?errno:EIO;
    while(s.count)close(s.directories[--s.count].fd);
    snprintf(r->stage,sizeof(r->stage),"%s",r->passed?"complete":stage);
    log_line("folder-fixture: slot=%d passed=%d stage=%s errno=%d created_dirs=%d created_files=%d checked=%d",slot,r->passed,r->stage,r->error,r->dirs_created,r->files_created,r->files_checked);
}
void folder_fixture_internal(const char *downloads){prepare(0,downloads);}
void folder_fixture_extended(void){prepare(1,"/mnt/ext0/ps4dm/downloads");}
void folder_fixture_json(jb_t *b)
{
    jb_printf(b,"{\"enabled\":true,\"name\":");jb_str(b,FOLDER_FIXTURE_NAME);jb_printf(b,",\"startup_only\":true,\"roots\":[");
    for(int i=0;i<2;i++){const result_t *r=&results[i];jb_printf(b,"%s{\"slot\":%d,\"attempted\":%s,\"passed\":%s,\"errno\":%d,\"directories_created\":%d,\"files_created\":%d,\"files_checked\":%d,\"stage\":",i?",":"",i,r->attempted?"true":"false",r->passed?"true":"false",r->error,r->dirs_created,r->files_created,r->files_checked);jb_str(b,r->stage);jb_printf(b,"}");}
    jb_printf(b,"]}");
}
#ifdef PS4DM_TEST_FOLDER_FIXTURE
void folder_fixture_test_prepare(int slot,const char *downloads){prepare(slot,downloads);}
#endif
#else
void folder_fixture_internal(const char *downloads){(void)downloads;}
void folder_fixture_extended(void){}
void folder_fixture_json(jb_t *b){jb_printf(b,"{\"enabled\":false,\"startup_only\":true}");}
#endif
