#include "drive_runtime.h"
#include "util.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int runtime_phase;
int __real_open(const char *,int,...);
int __wrap_open(const char *path,int flags,...)
{
    assert(!runtime_phase && path[0]=='/');
    mode_t mode=0;if(flags&O_CREAT){va_list a;va_start(a,flags);mode=(mode_t)va_arg(a,int);va_end(a);}
    return __real_open(path,flags,mode);
}
int main(int argc,char **argv)
{
    assert(argc==5);
    int dir=open(argv[1],O_RDONLY|O_DIRECTORY);assert(dir>=0);struct stat st;assert(fstat(dir,&st)==0);
    assert(drive_runtime_prepare(0,argv[1],dir,(uint64_t)st.st_dev));
    assert(!drive_runtime_prepare(0,argv[1],dir,(uint64_t)st.st_dev));close(dir);
    char error[192]="";
    assert(!drive_runtime_start(0,argv[2],error,sizeof(error))); /* Explicit verification required. */
    if(!strcmp(argv[4],"move")) {
        char away[4096];snprintf(away,sizeof(away),"%s.moved",argv[1]);
        assert(rename(argv[1],away)==0 && mkdir(argv[1],0700)==0);
    }
    runtime_phase=1;
    assert(drive_runtime_verify(0,error,sizeof(error)));
    assert(!drive_runtime_start(2,argv[2],error,sizeof(error)));
    assert(!drive_runtime_start(0,"file:///tmp/test",error,sizeof(error)));
    assert(!drive_runtime_start(0,"http://user:pass@127.0.0.1/",error,sizeof(error)));
    assert(drive_runtime_start(0,argv[2],error,sizeof(error)));
    assert(!drive_runtime_start(0,argv[2],error,sizeof(error)));
    drive_runtime_info_t info;
    long long end=now_ms()+20000;
    do {drive_runtime_get(0,&info);if(!info.busy)break;
        if(!strcmp(argv[4],"cancel") && info.bytes>0){drive_runtime_stop();break;}
        sleep_ms(10);
    } while(now_ms()<end);
    drive_runtime_get(0,&info);assert(!info.busy);
    if(!strcmp(argv[4],"ok") || !strcmp(argv[4],"move")) {
        assert(!strcmp(info.state,"done") && info.bytes==atoll(argv[3]));
        unsigned char data[8192];long long offset=0;
        while(offset<info.bytes){int n=drive_runtime_read(0,offset,data,sizeof(data));assert(n>0);
            for(int j=0;j<n;j++)assert(data[j]==(unsigned char)((offset+j)%251));
            offset+=n;}
    } else assert(!strcmp(info.state,"failed") && info.error[0]);
    drive_runtime_stop();drive_runtime_stop();drive_runtime_get(0,&info);assert(!info.ready);
    puts("runtime descriptor test passed");return 0;
}
