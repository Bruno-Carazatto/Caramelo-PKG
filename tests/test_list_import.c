#include "list_import.h"
#include "http.h"
#include "util.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(int argc,char **argv)
{
    assert(argc==3);char dir[]="/tmp/list-import.XXXXXX",err[192]="",file[1024];assert(mkdtemp(dir));catalog_init(dir);assert(http_init());
    assert(catalog_add("https://example.com/base.pkg","Base",err,sizeof(err)));
    snprintf(file,sizeof(file),"%s/download.pkg",dir);FILE *f=fopen(file,"wb");assert(f);fputs("preserved",f);fclose(f);
    assert(!list_import_start("file:///etc/passwd",err,sizeof(err)));
    assert(!list_import_start("https://user:pass@example.com/list.json",err,sizeof(err)));
    assert(!list_import_confirm(err,sizeof(err)));
    assert(list_import_start(argv[1],err,sizeof(err)));
    list_import_view_t view;long long end=now_ms()+12000;
    if(!strcmp(argv[2],"cancel-read")){
        do{list_import_snapshot(&view,0);if(view.bytes || !view.busy)break;sleep_ms(2);}while(now_ms()<end);
        list_import_cancel();
    }
    do{list_import_snapshot(&view,0);if(!view.busy)break;sleep_ms(2);}while(now_ms()<end);
    assert(!view.busy && catalog_count()==1);int preview=view.state,added=view.added,duplicates=view.duplicates;
    int accepted=-1;
    if(!strcmp(argv[2],"confirm")){assert(view.state==LIST_PREVIEW);accepted=list_import_confirm(err,sizeof(err));assert(accepted);assert(!list_import_confirm(err,sizeof(err)));}
    else if(!strcmp(argv[2],"stale")){assert(view.state==LIST_PREVIEW);assert(catalog_add("https://example.com/concurrent.pkg","Concurrent",err,sizeof(err)));accepted=list_import_confirm(err,sizeof(err));assert(!accepted && catalog_count()==2);}
    else if(!strcmp(argv[2],"write-fail")){assert(view.state==LIST_PREVIEW);snprintf(file,sizeof(file),"%s/catalog.json.tmp",dir);assert(!mkdir(file,0700));accepted=list_import_confirm(err,sizeof(err));assert(!accepted && catalog_count()==1);rmdir(file);}
    else if(!strcmp(argv[2],"cancel")){assert(view.state==LIST_PREVIEW);list_import_cancel();}
    else if(!strcmp(argv[2],"error")){assert(view.state==LIST_ERROR);}
    else assert(!strcmp(argv[2],"cancel-read") && view.state==LIST_IDLE);
    int after=catalog_count();catalog_init(dir);assert(catalog_count()==after);list_import_snapshot(&view,0);
    snprintf(file,sizeof(file),"%s/download.pkg",dir);char marker[32]={0};f=fopen(file,"rb");assert(f);assert(fread(marker,1,31,f)==9);fclose(f);assert(!strcmp(marker,"preserved"));unlink(file);
    printf("{\"preview_state\":%d,\"after_state\":%d,\"added\":%d,\"duplicates\":%d,\"accepted\":%d,\"catalog_after\":%d,\"marker_preserved\":true}\n",preview,view.state,added,duplicates,accepted,after);
    list_import_cancel();snprintf(file,sizeof(file),"%s/catalog.json",dir);unlink(file);rmdir(dir);return 0;
}
