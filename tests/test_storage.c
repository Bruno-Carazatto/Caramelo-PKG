#include "storage.h"
#include "permissions.h"
#include <assert.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char state[4096], saved[4096];
static int visible=1, available=1, permission_fatal, restore_allowed=1, restores, selected=-1;
static int select_ok[PERMISSIONS_PROFILE_COUNT], writable[PERMISSIONS_PROFILE_COUNT];
static int cas[PERMISSIONS_PROFILE_COUNT], calls[PERMISSIONS_PROFILE_COUNT];
static long long space[PERMISSIONS_PROFILE_COUNT];
void log_line(const char *format, ...) { (void)format; }
int thread_start(pthread_t *t,void *(*fn)(void *),void *arg,const char *name)
{ (void)name; return pthread_create(t,NULL,fn,arg)==0; }
static void show(int on)
{
    if (on != visible) { assert(rename(on ? saved : state,on ? state : saved)==0); visible=on; }
}
int permissions_init(void) { selected=-1; if (available) show(0); return permission_fatal?-1:available; }
int permissions_select_profile(unsigned p)
{
    assert(p<PERMISSIONS_PROFILE_COUNT); calls[p]++;
    if (!select_ok[p]) return 0;
    selected=(int)p; show(writable[p]); return 1;
}
int permissions_stop(void) { restores++; if (!restore_allowed) return 0; show(1); return 1; }
long long fs_free_bytes(const char *path) { (void)path; assert(selected>=0); return space[selected]; }
int http_trust_count(void) { assert(selected>=0); return cas[selected]; }
static void defaults(void)
{
    show(1); available=restore_allowed=1; restores=0; selected=-1;
    for (unsigned i=0;i<PERMISSIONS_PROFILE_COUNT;i++) { select_ok[i]=writable[i]=1; cas[i]=168; space[i]=1234; calls[i]=0; }
}
static void empty(const char *path)
{
    DIR *d=opendir(path); assert(d); struct dirent *e;
    while ((e=readdir(d))) assert(!strcmp(e->d_name,".") || !strcmp(e->d_name,".."));
    closedir(d);
}
int main(void)
{
    char root[]="/tmp/ps4dm-storage.XXXXXX", downloads[4096], absent[4096]; assert(mkdtemp(root));
    snprintf(downloads,sizeof(downloads),"%s/downloads",root); snprintf(state,sizeof(state),"%s/state",root);
    snprintf(saved,sizeof(saved),"%s/saved",root); snprintf(absent,sizeof(absent),"%s/absent",root);
    assert(mkdir(downloads,0700)==0 && mkdir(state,0700)==0);
    defaults(); assert(storage_prepare(downloads,state) && selected==0 && restores==0); empty(state); empty(downloads);
    defaults(); space[0]=-1; assert(storage_prepare(downloads,state) && selected==1 && calls[0]==1 && calls[1]==1);
    defaults(); cas[0]=0; cas[1]=-1; space[2]=-1;
    assert(storage_prepare(downloads,state) && selected==3 && restores==0);
    defaults(); for (unsigned i=0;i<PERMISSIONS_PROFILE_COUNT;i++) writable[i]=0;
    assert(storage_prepare(downloads,state) && restores==1 && visible);
    defaults(); select_ok[0]=0; assert(storage_prepare(downloads,state) && restores==1 && calls[1]==0);
    defaults(); for (unsigned i=0;i<PERMISSIONS_PROFILE_COUNT;i++) writable[i]=0;
    restore_allowed=0; assert(!storage_prepare(downloads,state) && restores==1); show(1);
    defaults(); available=0; assert(storage_prepare(downloads,state) && restores==0 && calls[0]==0);
    assert(!storage_prepare(downloads,absent));
    defaults(); space[0]=0; assert(storage_prepare(downloads,state) && selected==0 && restores==0);
    defaults();permission_fatal=1;assert(storage_prepare(downloads,state)==-1 && calls[0]==0);permission_fatal=0;show(1);
    empty(state); empty(downloads); assert(rmdir(downloads)==0 && rmdir(state)==0 && rmdir(root)==0);
    puts("test_storage: write/space/CA gate, bounded profiles, zero free space, complete rollback, refusal and temporary cleanup passed");
    return 0;
}
