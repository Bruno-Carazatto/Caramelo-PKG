#include "pkg_info.h"
#include <fcntl.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct {int fd,fragment;long long size;} input_t;
static int read_at(void *ctx,long long off,void *buf,size_t n)
{
    input_t *in=ctx;assert(off>=0 && off<=in->size && (long long)n<=in->size-off);
    if(in->fragment && n>7)n=7;
    return (int)pread(in->fd,buf,n,(off_t)off);
}
int main(int argc,char **argv)
{
    assert(argc>=2);input_t in={.fd=open(argv[1],O_RDONLY),.fragment=argc>2};assert(in.fd>=0);
    struct stat st;assert(fstat(in.fd,&st)==0);in.size=st.st_size;
    pkg_info_t info;char error[192]="";int ok=pkg_inspect(read_at,&in,in.size,&info,error,sizeof(error));close(in.fd);
    jb_t b;jb_init(&b);jb_printf(&b,"{\"ok\":%s,\"result\":",ok?"true":"false");if(ok)pkg_info_json(&info,&b);else jb_str(&b,error);
    jb_printf(&b,"}");puts(b.buf);jb_free(&b);return 0;
}
