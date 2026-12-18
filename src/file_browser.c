#include "file_browser.h"
#include "fs.h"
#include "path.h"
#include "util.h"
#include "log.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define FB_EXAMINED 8192
#define FB_MILLISECONDS 4000
#define FB_ANCHORS 48
static int links_captured;
static struct {fb_root_t info;char path[FS_PATH_MAX];fb_entry_t entries[FB_NODES];} snapshots[FB_ROOTS];
typedef struct {char path[FS_PATH_MAX];int fd;struct stat identity;} anchor_t;
typedef struct {anchor_t anchors[FB_ANCHORS];int used,slot;long long began;} capture_t;
static int same(const struct stat *a,const struct stat *b){return a->st_dev==b->st_dev && a->st_ino==b->st_ino && S_ISDIR(a->st_mode) && S_ISDIR(b->st_mode);}
static int open_dir(const char *path,struct stat *st)
{
    int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return -1;
    if(fstat(fd,st)!=0 || !S_ISDIR(st->st_mode)) {int e=errno?errno:ENOTDIR;close(fd);errno=e;return -1;}
    return fd;
}
static int valid(capture_t *c)
{
    for(int i=0;i<c->used;i++){
        struct stat st;int fd=open_dir(c->anchors[i].path,&st);
        int ok=fd>=0 && same(&st,&c->anchors[i].identity);
        if(fd>=0)close(fd);
        if(!ok){errno=ESTALE;return 0;}
    }
    return 1;
}
static int anchor(capture_t *c,const char *path)
{
    if(c->used==FB_ANCHORS){errno=EOVERFLOW;return 0;}
    anchor_t *a=&c->anchors[c->used];a->fd=open_dir(path,&a->identity);
    if(a->fd<0)return 0;
    snprintf(a->path,sizeof(a->path),"%s",path);c->used++;return 1;
}
static int filename_ok(const char *name)
{
    const unsigned char *p=(const unsigned char *)name;
    if(!*p || strlen(name)>255 || strchr(name,'/') || !strcmp(name,".") || !strcmp(name,".."))return 0;
    while(*p){unsigned c=*p++;if(c<32 || c==127)return 0;if(c<128)continue;
        unsigned n=c>=0xc2 && c<=0xdf?1:c>=0xe0 && c<=0xef?2:c>=0xf0 && c<=0xf4?3:99;
        if(n==99)return 0;
        unsigned cp=c&((1u<<(6-n))-1);
        for(unsigned i=0;i<n;i++){if(*p<0x80 || *p>0xbf)return 0;cp=(cp<<6)|(*p++&63);}
        if((n==2 && cp<0x800) || (n==3 && cp<0x10000) || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff))return 0;
    }
    return 1;
}
static void scan(capture_t *c,int node,int depth)
{
    fb_root_t *info=&snapshots[c->slot].info;fb_entry_t *entries=snapshots[c->slot].entries,*dir=&entries[node];
    if(depth>=FB_DEPTH){dir->limited=info->limited=1;return;}
    if(!valid(c)){dir->error=errno;return;}
    int copied=dup(c->anchors[c->used-1].fd);
    if(copied<0){dir->error=errno;return;}
    DIR *stream=fdopendir(copied);
    if(!stream){dir->error=errno;close(copied);return;}
    dir->scanned=1;
    for(;;){
        if(info->count==FB_NODES || info->examined==FB_EXAMINED || now_ms()-c->began>=FB_MILLISECONDS){dir->limited=info->limited=1;break;}
        errno=0;struct dirent *item=readdir(stream);if(!item){if(errno)dir->error=errno;break;}
        if(!strcmp(item->d_name,".") || !strcmp(item->d_name,".."))continue;
        info->examined++;int id=info->count++;fb_entry_t *e=&entries[id];e->parent=node;e->size=-1;e->group=FB_GROUP_OTHER;
        if(!filename_ok(item->d_name)){snprintf(e->name,sizeof(e->name),"[nome não exibível]");e->error=EILSEQ;continue;}
        snprintf(e->name,sizeof(e->name),"%s",item->d_name);
        char path[FS_PATH_MAX];struct stat st;
        if(snprintf(path,sizeof(path),"%s/%s",c->anchors[c->used-1].path,item->d_name)>=(int)sizeof(path)){e->error=ENAMETOOLONG;continue;}
        if(!valid(c)){e->error=dir->error=errno;break;}
        if(path_lstat(path,&st)!=0){e->error=errno;continue;}
        e->type=S_ISDIR(st.st_mode)?FB_DIRECTORY:S_ISREG(st.st_mode)?FB_FILE:S_ISLNK(st.st_mode)?FB_LINK:FB_OTHER;
        if((uint64_t)st.st_dev!=(uint64_t)c->anchors[c->used-1].identity.st_dev){e->error=EXDEV;continue;}
        if(e->type==FB_DIRECTORY)e->group=FB_GROUP_NONE;
        if(e->type==FB_FILE){
            e->size=(long long)st.st_size;
            if(!strncmp(e->name,"caramelo-queue-",sizeof("caramelo-queue-")-1) || !strncmp(e->name,"caramelo-probe-",sizeof("caramelo-probe-")-1) || !strncmp(e->name,"caramelo-download-runtime-",sizeof("caramelo-download-runtime-")-1))e->group=FB_GROUP_AUXILIARY;
        }
        if(e->type==FB_DIRECTORY){
            if(!anchor(c,path)){e->error=errno;continue;}
            if(!same(&st,&c->anchors[c->used-1].identity))e->error=ESTALE;
            else scan(c,id,depth+1);
            close(c->anchors[--c->used].fd);
        }
        if(!valid(c)){e->error=dir->error=errno;break;}
    }
    if(closedir(stream)!=0 && !dir->error)dir->error=errno;
}
static void capture(int slot,const char *path)
{
    if(slot<0 || slot>=FB_ROOTS || snapshots[slot].info.captured)return;
    fb_root_t *info=&snapshots[slot].info;info->captured=1;
    if(!path || path[0]!='/' || strlen(path)>=FS_PATH_MAX || !strcmp(path,"/")){info->error=EINVAL;return;}
    capture_t c={.slot=slot,.began=now_ms()};char prefix[FS_PATH_MAX]="";
    /* Fixed/bootstrap roots only. Reject symlink/dot ancestors, no cwd changes.
     * Absolute identity checks are bounded startup guards, not atomic openat. */
    if(!anchor(&c,"/")){info->error=errno;return;}
    const char *at=path+1;size_t used=0;
    while(*at){const char *end=strchr(at,'/');size_t n=end?(size_t)(end-at):strlen(at);
        if(!n || (n==1 && at[0]=='.') || (n==2 && !memcmp(at,"..",2))){info->error=EINVAL;break;}
        prefix[used++]='/';memcpy(prefix+used,at,n);used+=n;prefix[used]=0;
        if(!anchor(&c,prefix)){info->error=errno;break;}
        at+=n;if(*at=='/')at++;
    }
    if(!info->error){
        fb_entry_t *root=&snapshots[slot].entries[0];root->parent=-1;root->type=FB_DIRECTORY;root->size=-1;
        snprintf(snapshots[slot].path,sizeof(snapshots[slot].path),"%s",c.anchors[c.used-1].path);
        info->available=1;info->count=1;scan(&c,0,0);
        if(!valid(&c)){info->available=0;info->error=errno;}
        else if(root->error)info->error=root->error;
    }
    while(c.used)close(c.anchors[--c.used].fd);
    log_line("file-browser: capture slot=%d available=%d nodes=%d limited=%d errno=%d",slot,info->available,info->count,info->limited,info->error);
}
void file_browser_capture_internal(const char *path){capture(0,path);}
void file_browser_capture_extended(void){capture(1,"/mnt/ext0/ps4dm/downloads");capture(2,"/mnt/ext1/ps4dm/downloads");}
int file_browser_root(int slot,fb_root_t *out){if(slot<0 || slot>=FB_ROOTS || !out)return 0;*out=snapshots[slot].info;return 1;}
int file_browser_get(int slot,int id,fb_entry_t *out){if(slot<0 || slot>=FB_ROOTS || id<0 || id>=snapshots[slot].info.count || !out)return 0;*out=snapshots[slot].entries[id];return 1;}
int file_browser_list(int slot,int parent,int *ids,int capacity)
{
    fb_entry_t folder;
    if(!ids || capacity<FB_NODES || !file_browser_get(slot,parent,&folder) || folder.type!=FB_DIRECTORY)return -1;
    int count=0;
    for(int id=1;id<snapshots[slot].info.count;id++)if(snapshots[slot].entries[id].parent==parent){
        const fb_entry_t *e=&snapshots[slot].entries[id];int pos=count;
        while(pos){const fb_entry_t *old=&snapshots[slot].entries[ids[pos-1]];
            int ep=e->type==FB_DIRECTORY?0:e->group==FB_GROUP_QUEUE?1:e->group==FB_GROUP_AUXILIARY?3:2;
            int op=old->type==FB_DIRECTORY?0:old->group==FB_GROUP_QUEUE?1:old->group==FB_GROUP_AUXILIARY?3:2;
            int cmp=ep!=op?ep-op:strcasecmp(e->name,old->name);
            if(cmp>=0)break;
            ids[pos]=ids[pos-1];pos--;
        }
        ids[pos]=id;count++;
    }
    return count;
}
int file_browser_relative(int slot,int id,char *out,size_t n)
{
    if(!out || !n)return 0;
    out[0]=0;fb_entry_t e;int ancestors[FB_DEPTH+1],count=0;
    while(id>0){if(count==FB_DEPTH+1 || !file_browser_get(slot,id,&e))return 0;ancestors[count++]=id;id=e.parent;}
    if(id!=0 || !file_browser_get(slot,0,&e))return 0;
    size_t used=0;out[used++]='/';if(used==n){out[0]=0;return 0;}out[used]=0;
    while(count){file_browser_get(slot,ancestors[--count],&e);size_t len=strlen(e.name);
        if(used+len+(count?1:0)>=n){out[0]=0;return 0;}memcpy(out+used,e.name,len);used+=len;if(count)out[used++]='/';out[used]=0;
    }
    return 1;
}
int file_browser_classify_queue(const char *json)
{
    if(links_captured || !json || !json_get(json,"downloads"))return 0;
    const char *p=json_get(json,"downloads"),*item;int examined=0;
    while((p=json_next(p,&item))!=NULL && examined++<64){
        long long id=json_num(item,"id",0);char path[FS_PATH_MAX+300];
        if(id<=0 || id>2147483647LL || !json_str(item,"stored_path",path,sizeof(path)))continue;
        for(int slot=0;slot<FB_ROOTS;slot++)if(snapshots[slot].info.available){
            for(int n=1;n<snapshots[slot].info.count;n++){
                fb_entry_t *entry=&snapshots[slot].entries[n];char relative[FS_PATH_MAX],full[FS_PATH_MAX*2];
                if(entry->type!=FB_FILE || entry->error || !file_browser_relative(slot,n,relative,sizeof(relative)))continue;
                if(snprintf(full,sizeof(full),"%s%s",snapshots[slot].path,relative)>=(int)sizeof(full) || strcmp(full,path))continue;
                if(!entry->queue_id)entry->queue_id=(int)id;
                else if(entry->queue_id!=(int)id)entry->queue_id=-1;
                entry->group=entry->queue_id<0?FB_GROUP_AMBIGUOUS:FB_GROUP_QUEUE;
            }
        }
    }
    links_captured=1;return 1;
}
void file_browser_json(jb_t *b)
{
    jb_printf(b,"{\"queue_links_captured\":%s,",links_captured?"true":"false");
    jb_printf(b,"\"scope\":\"startup_download_directories\",\"read_only\":true,\"live\":false,\"limits\":{\"nodes_per_root\":%d,\"depth\":%d,\"examined_per_root\":%d,\"milliseconds_per_root\":%d},\"roots\":[",FB_NODES,FB_DEPTH,FB_EXAMINED,FB_MILLISECONDS);
    for(int slot=0;slot<FB_ROOTS;slot++){
        const fb_root_t *r=&snapshots[slot].info;
        jb_printf(b,"%s{\"slot\":%d,\"captured\":%s,\"available\":%s,\"errno\":%d,\"limited\":%s,\"examined\":%d,\"entries\":[",slot?",":"",slot,r->captured?"true":"false",r->available?"true":"false",r->error,r->limited?"true":"false",r->examined);
        for(int id=0;id<r->count;id++){const fb_entry_t *e=&snapshots[slot].entries[id];
            jb_printf(b,"%s{\"id\":%d,\"parent\":%d,\"type\":%d,\"name\":",id?",":"",id,e->parent,e->type);jb_str(b,e->name);
            jb_printf(b,",\"size\":%lld,\"errno\":%d,\"scanned\":%s,\"limited\":%s,\"group\":%d,\"queue_id\":%d}",e->size,e->error,e->scanned?"true":"false",e->limited?"true":"false",e->group,e->queue_id);
        }
        jb_printf(b,"]}");
    }
    jb_printf(b,"]}");
}
#ifdef PS4DM_TEST_FILE_BROWSER
void file_browser_test_capture(const char *const paths[FB_ROOTS]){memset(snapshots,0,sizeof(snapshots));links_captured=0;for(int i=0;i<FB_ROOTS;i++)capture(i,paths[i]);}
#endif
