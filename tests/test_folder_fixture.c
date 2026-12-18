#include "folder_fixture.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
int __real_open(const char *path,int flags,...);
int __wrap_open(const char *path,int flags,...)
{
    mode_t mode=0;assert(flags&O_NOFOLLOW);assert(flags&O_NONBLOCK);assert(!(flags&(O_TRUNC|O_APPEND)));
    if((flags&O_ACCMODE)!=O_RDONLY){assert((flags&(O_CREAT|O_EXCL))==(O_CREAT|O_EXCL));va_list args;va_start(args,flags);mode=(mode_t)va_arg(args,int);va_end(args);assert(mode==0600);}
    return __real_open(path,flags,mode);
}
ssize_t __real_write(int fd,const void *p,size_t n);
ssize_t __wrap_write(int fd,const void *p,size_t n){if(getenv("FF_TEST_FAIL_WRITE")){errno=ENOSPC;return -1;}return __real_write(fd,p,n);}
int descriptors(void){DIR *d=opendir("/proc/self/fd");assert(d);int n=0;while(readdir(d))n++;closedir(d);return n;}
int main(int argc,char **argv)
{
    assert(argc==3);int before=descriptors();folder_fixture_test_prepare(0,argv[1]);folder_fixture_test_prepare(1,argv[2]);assert(descriptors()==before);
    jb_t a,b;jb_init(&a);folder_fixture_json(&a);folder_fixture_test_prepare(0,argv[1]);folder_fixture_test_prepare(1,argv[2]);jb_init(&b);folder_fixture_json(&b);assert(!a.failed && !b.failed && !strcmp(a.buf,b.buf));puts(b.buf);jb_free(&a);jb_free(&b);return 0;
}
