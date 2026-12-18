#include "file_browser.h"
#include "util.h"
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int runtime_phase,opens;
int __real_open(const char *path,int flags,...);
int __wrap_open(const char *path,int flags,...)
{
    assert(!runtime_phase);assert((flags&O_ACCMODE)==O_RDONLY);assert(!(flags&(O_CREAT|O_TRUNC|O_APPEND)));
    assert(flags&O_NOFOLLOW);opens++;return __real_open(path,flags);
}
long long __real_now_ms(void);
long long __wrap_now_ms(void){static long long tick;if(getenv("FB_TEST_TIMEOUT"))return tick+=2500;return __real_now_ms();}
static int descriptors(void){DIR *d=opendir("/proc/self/fd");assert(d);int n=0;while(readdir(d))n++;closedir(d);return n;}
int main(int argc,char **argv)
{
    assert(argc==4);const char *roots[]={argv[1],argv[2],argv[3]};int before=descriptors();
    file_browser_test_capture(roots);assert(before==descriptors());assert(opens>0);runtime_phase=1;
    fb_entry_t row;fb_root_t root;int ids[FB_NODES];char path[1024],small[1];
    assert(!file_browser_root(-1,&root));assert(!file_browser_root(FB_ROOTS,&root));assert(!file_browser_get(0,-1,&row));
    assert(file_browser_list(0,0,ids,FB_NODES-1)==-1);assert(!file_browser_relative(0,0,small,sizeof(small)));
    for(int slot=0;slot<FB_ROOTS;slot++){
        assert(file_browser_root(slot,&root));
        for(int id=0;id<root.count;id++){
            assert(file_browser_get(slot,id,&row));assert(file_browser_relative(slot,id,path,sizeof(path)));
            if(row.type!=FB_DIRECTORY){assert(file_browser_list(slot,id,ids,FB_NODES)==-1);continue;}
            int count=file_browser_list(slot,id,ids,FB_NODES);assert(count>=0);
            for(int i=0;i<count;i++){fb_entry_t child;assert(file_browser_get(slot,ids[i],&child));assert(child.parent==id);}
        }
    }
    jb_t b;jb_init(&b);file_browser_json(&b);assert(!b.failed);puts(b.buf);jb_free(&b);
    return 0;
}
