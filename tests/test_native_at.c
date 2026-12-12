#include "path.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int calls,reject_directory=1,injected_error,last_flags;
int path_test_native_openat(int parent,const char *name,int flags,mode_t mode)
{
    calls++;last_flags=flags;
    assert(flags&O_NOFOLLOW);assert(flags&O_NONBLOCK);
    if(injected_error){errno=injected_error;return -1;}
    if(reject_directory&&(flags&O_DIRECTORY)){errno=EINVAL;return -1;}
    return openat(parent,name,flags,mode);
}
int main(void)
{
    char tmp[]="/tmp/native-at-test.XXXXXX";assert(mkdtemp(tmp));int parent=open(tmp,O_RDONLY|O_DIRECTORY);assert(parent>=0);
    assert(mkdirat(parent,"folder",0700)==0);
    int compat=0,before=calls,fd=path_openat(parent,"folder",O_RDONLY|O_DIRECTORY,0,&compat);
    assert(fd>=0&&compat==EINVAL&&calls==before+2&&!(last_flags&O_DIRECTORY));close(fd);
    fd=openat(parent,"regular",O_RDWR|O_CREAT|O_EXCL,0600);assert(fd>=0);assert(write(fd,"preservar",9)==9);close(fd);
    assert(path_openat(parent,"regular",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==ENOTDIR);
    assert(symlinkat("folder",parent,"link")==0);
    assert(path_openat(parent,"link",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==ELOOP);
    assert(mkfifoat(parent,"fifo",0600)==0);
    assert(path_openat(parent,"fifo",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==ENOTDIR); // NONBLOCK protects the post-open type check
    before=calls;
    const char *bad[]={"/absolute","nested/file","..",".",""};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(path_openat(parent,bad[i],O_RDONLY,0,&compat)<0&&errno==EINVAL);
    assert(path_openat(parent,"regular",O_WRONLY|O_TRUNC,0600,&compat)<0&&errno==EINVAL);
    assert(path_openat(parent,"regular",O_WRONLY|O_CREAT,0600,&compat)<0&&errno==EINVAL);assert(calls==before);
    assert(path_openat(-1,"folder",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==EBADF);assert(calls==before);
    fd=path_openat(parent,"new",O_RDWR|O_CREAT|O_EXCL,0600,&compat);assert(fd>=0&&!compat);struct stat st;assert(fstat(fd,&st)==0&&(st.st_mode&0777)==0600);close(fd);
    assert(path_openat(parent,"new",O_RDWR|O_CREAT|O_EXCL,0600,&compat)<0&&errno==EEXIST);
    injected_error=EACCES;before=calls;assert(path_openat(parent,"folder",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==EACCES&&calls==before+1&&compat==0);
    injected_error=ENOSYS;before=calls;assert(path_openat(parent,"folder",O_RDONLY|O_DIRECTORY,0,&compat)<0&&errno==ENOSYS&&calls==before+1);
    injected_error=0;reject_directory=0;before=calls;fd=path_openat(parent,"folder",O_RDONLY|O_DIRECTORY,0,&compat);assert(fd>=0&&calls==before+1&&!compat);close(fd);
    fd=openat(parent,"regular",O_RDONLY);assert(fd>=0);char saved[10]={0};assert(read(fd,saved,9)==9&&!strcmp(saved,"preservar"));close(fd);
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(path_unlinkat(parent,bad[i])<0&&errno==EINVAL);
    assert(path_unlinkat(parent,"regular")==0);assert(path_unlinkat(parent,"regular")<0&&errno==ENOENT);
    unlinkat(parent,"new",0);unlinkat(parent,"link",0);unlinkat(parent,"fifo",0);unlinkat(parent,"folder",AT_REMOVEDIR);close(parent);rmdir(tmp);
    puts("test_native_at: EINVAL directory retry, mandatory no-follow/nonblocking, post-open type validation, exclusive creation, path fencing and refused native calls passed");return 0;
}
