#include "apps.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int allow_query,calls;
int installer_query_titles(const char ids[][10],int count,int *present,int *errors,int *term_error,char *err,size_t n){
    while(!__atomic_load_n(&allow_query,__ATOMIC_ACQUIRE))usleep(1000);
    calls++;
    for(int i=0;i<count;i++)for(int j=i+1;j<count;j++)assert(strcmp(ids[i],ids[j]));
    const char *mode=getenv("APPS_QUERY_MODE");
    if(!strcmp(mode,"refused")){snprintf(err,n,"Instalador ocupado.");return 0;}
    for(int i=0;i<count;i++){errors[i]=!strcmp(mode,"partial") && !strcmp(ids[i],"CRML00003")?-11:0;present[i]=!strcmp(mode,"all_present")?1:strcmp(ids[i],"CRML00001")!=0;}
    *term_error=!strcmp(mode,"term")?-33:0;return 1;
}
int main(int argc,char **argv){
    assert(argc==4);const char *roots[]={argv[1],argv[2],argv[3]};apps_test_capture(roots);
    if(getenv("APPS_QUERY_MODE")){char err[192]="";assert(apps_query_start(err,sizeof(err)));assert(!apps_query_start(err,sizeof(err)));__atomic_store_n(&allow_query,1,__ATOMIC_RELEASE);apps_query_stop();assert(calls==1);}
    apps_entry_t snapshot[APPS_MAX];apps_query_t summary;
    assert(apps_snapshot(NULL,APPS_MAX,&summary)==-1);
    assert(apps_snapshot(snapshot,APPS_MAX-1,&summary)==-1);
    assert(apps_snapshot(snapshot,APPS_MAX,NULL)==-1);
    int count=apps_snapshot(snapshot,APPS_MAX,&summary);assert(count==apps_count());
    for(int i=0;i<count;i++){apps_entry_t row;assert(apps_get(i,&row));assert(!memcmp(&row,&snapshot[i],sizeof(row)));}
    jb_t b;jb_init(&b);apps_json(&b);assert(!b.failed);puts(b.buf);jb_free(&b);return 0;
}
