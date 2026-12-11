#include "drive_boot.h"
#include "drives.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
static int rootfd,present=1,readonly,stale,duplicate_error,deny_ownership,ownership_changes;
static int relative_attempts,collisions,block_creations,preparing,owner_installed,owner_denials;
static char original[4096],preparation_stage[40];
static int mkdir_owner_denials,preparation_passed;
void log_line(const char *format,...)
{
    if(strncmp(format,"drive-boot: absolute phase=",26))return;
    va_list a;va_start(a,format);
    const char *phase=va_arg(a,const char *);(void)va_arg(a,unsigned);
    int passed=va_arg(a,int);const char *stage=va_arg(a,const char *);
    if(!strcmp(phase,"prepare")){preparation_passed=passed;snprintf(preparation_stage,sizeof(preparation_stage),"%s",stage);}
    va_end(a);
}
int mkdir(const char *path,mode_t mode)
{
    if(preparing && owner_installed && strstr(path,"/ps4dm")) {
        mkdir_owner_denials++;errno=EACCES;return -1;
    }
    return (int)syscall(SYS_mkdir,path,mode);
}
int fchdir(int fd){(void)fd;assert(!"bootstrap must not change cwd");return -1;}
int fchown(int fd,uid_t owner,gid_t group)
{
    ownership_changes++;
    if(deny_ownership){errno=EACCES;return -1;}
    int r=(int)syscall(SYS_fchown,fd,owner,group);
    if(r==0)owner_installed=1;
    return r;
}
int __real_open(const char *path,int flags,...);
int __wrap_open(const char *path,int flags,...)
{
    mode_t mode=0;
    if(flags&O_CREAT){va_list a;va_start(a,flags);mode=(mode_t)va_arg(a,int);va_end(a);}
    if(path[0]!='/'){relative_attempts++;errno=EINVAL;return -1;}
    assert(flags&O_NOFOLLOW);assert(flags&O_NONBLOCK);
    if(preparing && owner_installed && strstr(path,"/ps4dm")) {
        owner_denials++;errno=EACCES;return -1;
    }
    if((flags&O_CREAT) && block_creations) {
        assert(flags&O_EXCL);
        int fd=__real_open(path,O_WRONLY|O_CREAT|O_EXCL,0600);assert(fd>=0);
        assert(write(fd,"keep",4)==4 && close(fd)==0);collisions++;
    }
    return __real_open(path,flags,mode);
}
int drives_get(int index,drive_info_t *d)
{
    memset(d,0,sizeof(*d));
    if(index!=1 || !present)return 1;
    struct stat st;assert(fstat(rootfd,&st)==0);
    d->present=d->mounted=1;d->read_only=readonly;d->free=100000;
    d->device=(uint64_t)st.st_dev+(stale?1:0);d->inode=(uint64_t)st.st_ino;
    extern char disk_path[1024];snprintf(d->path,sizeof(d->path),"%s",disk_path);
    return 1;
}
int permissions_dup_extended_root(unsigned index)
{
    assert(index==0);
    if(duplicate_error){errno=EACCES;return -1;}
    return dup(rootfd);
}
char disk_path[1024];
static int count(const char *path)
{
    DIR *d=opendir(path);assert(d);int n=0;struct dirent *e;
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,".."))n++;
    closedir(d);return n;
}
static drive_boot_result_t result(void){drive_boot_result_t r;drive_boot_get(0,&r);return r;}
static void unchanged(void){char cwd[4096];assert(getcwd(cwd,sizeof(cwd)) && !strcmp(cwd,original));}
int main(void)
{
    assert(getcwd(original,sizeof(original)));
    char temp[]="/tmp/caramelo-absolute-boot.XXXXXX";assert(mkdtemp(temp));
    char outside[1024],app[1100],downloads[1200],away[1100];
    snprintf(disk_path,sizeof(disk_path),"%s/disk",temp);snprintf(outside,sizeof(outside),"%s/outside",temp);
    snprintf(away,sizeof(away),"%s/away",temp);snprintf(app,sizeof(app),"%s/ps4dm",disk_path);
    snprintf(downloads,sizeof(downloads),"%s/downloads",app);
    assert(mkdir(disk_path,0700)==0 && mkdir(outside,0700)==0);
    rootfd=open(disk_path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);assert(rootfd>=0);
    present=0;assert(drive_boot_prepare() && !result().attempted);present=1;
    readonly=1;assert(drive_boot_prepare() && !result().attempted);readonly=0;
    stale=1;assert(drive_boot_prepare() && result().error==ESTALE && count(disk_path)==0);stale=0;
    duplicate_error=1;assert(drive_boot_prepare() && result().error==EACCES);duplicate_error=0;
    assert(symlink(outside,app)==0);
    assert(drive_boot_provision(getuid(),getgid()));
    assert(drive_boot_prepare() && !result().passed && !strcmp(result().stage,"open_ps4dm") && count(outside)==0);
    assert(unlink(app)==0 && mkdir(app,0700)==0 && symlink(outside,downloads)==0);
    assert(drive_boot_prepare() && !result().passed && !strcmp(result().stage,"create_downloads") && count(outside)==0);
    assert(unlink(downloads)==0 && rmdir(app)==0);
    preparing=1;deny_ownership=1;
    assert(drive_boot_provision(getuid(),getgid()) && count(disk_path)==0);deny_ownership=0;
    assert(drive_boot_provision(getuid(),getgid()) && ownership_changes==2);
    assert(access(downloads,F_OK)!=0 && count(app)==0 && owner_denials==0);
    assert(drive_boot_provision(getuid()+123,getgid()) && ownership_changes==2 && owner_denials==0);
    assert(mkdir_owner_denials==1 && preparation_passed && !strcmp(preparation_stage,"owner_check_deferred"));
    preparing=0;
    assert(drive_boot_prepare() && result().passed && count(downloads)==0 && ownership_changes==2);
    assert(chmod(downloads,0777)==0);
    assert(drive_boot_prepare() && !result().passed && result().error==EACCES);
    assert(chmod(downloads,0700)==0);
    assert(drive_boot_prepare() && result().passed && !strcmp(result().stage,"complete") && count(downloads)==0);
    unchanged();
    block_creations=1;assert(drive_boot_prepare() && !result().passed && result().error==EEXIST && collisions==8);
    block_creations=0;
    DIR *dir=opendir(downloads);assert(dir);struct dirent *e;
    while((e=readdir(dir)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")) {
        char path[1600],data[4];snprintf(path,sizeof(path),"%s/%s",downloads,e->d_name);
        int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);assert(fd>=0 && read(fd,data,4)==4 && !memcmp(data,"keep",4));
        close(fd);assert(unlink(path)==0);
    }
    closedir(dir);
    assert(rename(disk_path,away)==0 && mkdir(disk_path,0700)==0);
    assert(drive_boot_prepare() && !result().passed && result().error==ESTALE && count(disk_path)==0);
    assert(rmdir(disk_path)==0 && rename(away,disk_path)==0);
    assert(drive_boot_prepare() && result().passed && relative_attempts==0);unchanged();
    close(rootfd);
    assert(rmdir(downloads)==0 && rmdir(app)==0 && rmdir(disk_path)==0 && rmdir(outside)==0 && rmdir(temp)==0);
    puts("test_drive_boot: absolute-only IO, unchanged cwd, new-owner-only provisioning, symlink/stale/readonly refusal, exclusive collision preservation and cleanup passed");
}
