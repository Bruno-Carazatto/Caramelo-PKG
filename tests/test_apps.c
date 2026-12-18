#include "apps.h"
#include <assert.h>
#include <stdio.h>
int main(int argc,char **argv){assert(argc==4);const char *roots[]={argv[1],argv[2],argv[3]};apps_test_capture(roots);jb_t b;jb_init(&b);apps_json(&b);assert(!b.failed);puts(b.buf);jb_free(&b);return 0;}
