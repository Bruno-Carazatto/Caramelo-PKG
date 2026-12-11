#include "drive_boot.h"
#include "drive_runtime.h"
#include <string.h>

static drive_boot_result_t results[2];
void drive_boot_get(unsigned index, drive_boot_result_t *out)
{
    memset(out,0,sizeof(*out));
    if(index<2) *out=results[index];
}
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_DRIVE_BOOT)
#include "drives.h"
#include "permissions.h"
#include "log.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef PS4DM_ORBIS
#include <sys/syscall.h>
#include "Syscall.h"
#endif
static unsigned sequence;
typedef struct {
    int root,app,downloads;
    char root_path[FS_PATH_MAX],app_path[FS_PATH_MAX],downloads_path[FS_PATH_MAX];
    uint64_t device,inode;
} scope_t;
static int same_path(const char *path,int reference)
{
    int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0) return 0;
    struct stat a,b;
    int ok=fstat(fd,&a)==0 && fstat(reference,&b)==0 && S_ISDIR(a.st_mode) &&
           S_ISDIR(b.st_mode) && a.st_dev==b.st_dev && a.st_ino==b.st_ino;
    int error=ok?0:ESTALE;
    close(fd);if(error) errno=error;
    return ok;
}
static int scope_valid(const scope_t *s)
{
    return same_path(s->root_path,s->root) &&
           (s->app<0 || same_path(s->app_path,s->app)) &&
           (s->downloads<0 || same_path(s->downloads_path,s->downloads));
}
static int directory(const char *path,uint64_t device,int create,unsigned owner,unsigned group)
{
    int created=0;
    if(create) {
        created=mkdir(path,0700)==0;
        if(!created && errno!=EEXIST) {
            if(create==1 && (errno==EACCES || errno==EPERM))return -2;
            return -1;
        }
    }
    /* UID 0 may not reopen a private directory after ownership passed to UID 1.
     * Existing top directories are deferred to the original-ID phase, which
     * must validate type, owner and mode before creating children or files. */
    if(create==1 && !created)return -2;
    int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return -1;
    struct stat st;
    int r=fstat(fd,&st);
    if(r!=0 || !S_ISDIR(st.st_mode) || (uint64_t)st.st_dev!=device) {
        int error=r?errno:!S_ISDIR(st.st_mode)?ENOTDIR:EXDEV;
        close(fd);errno=error;return -1;
    }
    if(!created && (st.st_uid!=(uid_t)owner || (st.st_mode&0022))) {
        close(fd);errno=EACCES;return -1;
    }
    if(created && (create==1 || st.st_uid!=(uid_t)owner)) {
#ifdef PS4DM_ORBIS
        int changed=orbis_syscall(SYS_fchown,fd,owner,group);
#else
        int changed=fchown(fd,(uid_t)owner,(gid_t)group);
#endif
        if(changed!=0) {
            int error=errno;
            if(same_path(path,fd) && rmdir(path)!=0)
                log_line("drive-boot: empty new-directory cleanup failed errno=%d",errno);
            close(fd);errno=error;return -1;
        }
    }
    return fd;
}
static void probe(unsigned index,const drive_info_t *info,drive_boot_result_t *result,
                  int provisioning,unsigned owner,unsigned group)
{
    scope_t s={.root=-1,.app=-1,.downloads=-1,.device=info->device,.inode=info->inode};
    int file=-1,created=0,ok=0,error=0,deferred=0;
    const char *stage="root_identity";
    char path[FS_PATH_MAX]="";
    struct stat written={0},root;
    result->attempted=1;
    /* Paths come from the fixed drive table, never a request or user filename. */
    if(info->path[0]!='/' ||
       snprintf(s.root_path,sizeof(s.root_path),"%s",info->path)>=(int)sizeof(s.root_path) ||
       snprintf(s.app_path,sizeof(s.app_path),"%s/ps4dm",s.root_path)>=(int)sizeof(s.app_path) ||
       snprintf(s.downloads_path,sizeof(s.downloads_path),"%s/downloads",s.app_path)>=(int)sizeof(s.downloads_path)) {
        error=EINVAL;goto done;
    }
    s.root=permissions_dup_extended_root(index);
    if(s.root<0){error=errno;goto done;}
    if(fstat(s.root,&root)!=0){error=errno;goto done;}
    if(!S_ISDIR(root.st_mode) || (uint64_t)root.st_dev!=s.device || (uint64_t)root.st_ino!=s.inode) {
        error=ESTALE;goto done;
    }
    if(!scope_valid(&s)){error=errno;goto done;}
    stage=provisioning?"create_ps4dm":"open_ps4dm";
    s.app=directory(s.app_path,s.device,provisioning,owner,group);
    if(provisioning && s.app==-2){deferred=1;ok=1;goto done;}
    if(s.app<0){error=errno;goto done;}
    if(provisioning){ok=1;goto done;}
    if(!scope_valid(&s)){error=errno;goto done;}
    stage="create_downloads";
    s.downloads=directory(s.downloads_path,s.device,2,owner,group);
    if(s.downloads<0){error=errno;goto done;}
    if(!scope_valid(&s)){error=errno;goto done;}
    stage="create_test";
    for(int i=0;i<8;i++) {
        if(snprintf(path,sizeof(path),"%s/.caramelo-boot-%ld-%u",s.downloads_path,(long)getpid(),++sequence)>=(int)sizeof(path)) {
            error=ENAMETOOLONG;goto done;
        }
        if(!scope_valid(&s)){error=errno;goto done;}
        file=open(path,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_NONBLOCK,0600);
        if(file>=0 || errno!=EEXIST)break;
    }
    if(file<0){error=errno;goto done;}
    created=1;
    stage="file_identity";
    if(fstat(file,&written)!=0){error=errno;goto done;}
    if(!S_ISREG(written.st_mode) || (uint64_t)written.st_dev!=s.device || !scope_valid(&s)) {
        error=ESTALE;goto done;
    }
    const char payload[]="Caramelo PKG: verificacao de escrita na inicializacao.\n";
    char received[sizeof(payload)]={0};size_t used=0;
    stage="write";
    while(used<sizeof(payload)-1) {
        ssize_t n=write(file,payload+used,sizeof(payload)-1-used);
        if(n<0 && errno==EINTR)continue;
        if(n<=0){error=n<0?errno:EIO;goto done;}used+=(size_t)n;
    }
    stage="sync";if(fsync(file)!=0){error=errno;goto done;}
    stage="seek";if(lseek(file,0,SEEK_SET)!=0){error=errno;goto done;}
    stage="read";used=0;
    while(used<sizeof(payload)-1) {
        ssize_t n=read(file,received+used,sizeof(payload)-1-used);
        if(n<0 && errno==EINTR)continue;
        if(n<=0){error=n<0?errno:EIO;goto done;}used+=(size_t)n;
    }
    stage="compare";
    if(memcmp(payload,received,sizeof(payload)-1)){error=EIO;goto done;}
    ok=1;
done:
    if(created) {
        int check=-1;struct stat actual;
        if(scope_valid(&s))check=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
        if(check<0 || fstat(check,&actual)!=0 || !S_ISREG(written.st_mode) ||
           actual.st_dev!=written.st_dev || actual.st_ino!=written.st_ino) {
            ok=0;error=ESTALE;stage="cleanup_identity";
        } else if(unlink(path)!=0){ok=0;error=errno;stage="cleanup";}
        if(check>=0)close(check);
    }
    if(file>=0 && close(file)!=0){ok=0;error=errno;stage="close";}
#ifdef PS4DM_ORBIS
    if(!provisioning && ok && scope_valid(&s))drive_runtime_prepare(index,s.downloads_path,s.downloads,s.device);
#endif
    if(s.downloads>=0)close(s.downloads);
    if(s.app>=0)close(s.app);
    if(s.root>=0)close(s.root);
    result->passed=ok;result->error=ok?0:error;
    snprintf(result->stage,sizeof(result->stage),"%s",ok?(deferred?"owner_check_deferred":"complete"):stage);
    log_line("drive-boot: absolute phase=%s ext%u passed=%d stage=%s errno=%d",provisioning?"prepare":"write",index,ok,result->stage,result->error);
}
int drive_boot_provision(unsigned owner,unsigned group)
{
    if(owner==(unsigned)-1 || group==(unsigned)-1)return 1;
    for(unsigned i=0;i<2;i++) {
        drive_info_t info;drive_boot_result_t report={0};
        if(!drives_get((int)i+1,&info) || !info.present || !info.mounted || info.read_only!=0 || info.free<0)continue;
        probe(i,&info,&report,1,owner,group);
    }
    return 1;
}
int drive_boot_prepare(void)
{
    memset(results,0,sizeof(results));
    for(unsigned i=0;i<2;i++) {
        drive_info_t info;
        if(!drives_get((int)i+1,&info) || !info.present || !info.mounted || info.read_only!=0 || info.free<0)continue;
#ifdef PS4DM_ORBIS
        unsigned owner=(unsigned)orbis_syscall(SYS_geteuid);
#else
        unsigned owner=(unsigned)geteuid();
#endif
        probe(i,&info,&results[i],0,owner,0);
    }
    return 1;
}
#else
int drive_boot_provision(unsigned owner,unsigned group){(void)owner;(void)group;return 1;}
int drive_boot_prepare(void){return 1;}
#endif
