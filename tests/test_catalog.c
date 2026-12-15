#include "catalog.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
typedef struct {catalog_entry_t entry;const char *name;int ok;} rename_job;
static void *rename_thread(void *arg){rename_job *j=arg;char err[192];j->ok=catalog_rename_checked(&j->entry,j->name,err,sizeof(err));return NULL;}
static void test_metadata_changes(void)
{
    char dir[]="/tmp/catalog-metadata.XXXXXX",path[1024],err[192]="";assert(mkdtemp(dir));catalog_init(dir);
    const char *url="https://example.com/own.pkg?test=fixture";
    assert(catalog_add(url,"Original",err,sizeof(err)));
    assert(catalog_add("https://example.com/other.pkg","Other",err,sizeof(err)));
    catalog_entry_t first,other,now;assert(catalog_get(0,&first) && catalog_get(1,&other));
    /* Neighbor files model downloaded/installed data: catalog changes never touch them. */
    for(int i=0;i<2;i++){snprintf(path,sizeof(path),"%s/%s",dir,i?"installed.pkg":"download.pkg");FILE *f=fopen(path,"wb");assert(f);fputs("preserved-data",f);assert(!fclose(f));}
    const char *bad[]={"","   ","name\nline","name\tline","bad\x7f"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!catalog_rename_checked(&first,bad[i],err,sizeof(err)));
    char longname[129];memset(longname,'A',128);longname[128]=0;assert(!catalog_rename_checked(&first,longname,err,sizeof(err)));
    assert(!catalog_remove_checked(NULL,err,sizeof(err)));
    catalog_entry_t invalid=first;memset(invalid.url,'a',sizeof(invalid.url));assert(!catalog_remove_checked(&invalid,err,sizeof(err)));
    assert(catalog_rename_checked(&first,"  Nome atualizado  ",err,sizeof(err)));
    assert(catalog_get(0,&now) && !strcmp(now.name,"Nome atualizado") && !strcmp(now.url,url));
    assert(!catalog_remove_checked(&first,err,sizeof(err)));assert(!catalog_rename_checked(&first,"Stale",err,sizeof(err)));
    catalog_init(dir);assert(catalog_get(0,&now) && !strcmp(now.name,"Nome atualizado") && catalog_count()==2);
    /* Failed persistence keeps both memory and prior disk value intact. */
    snprintf(path,sizeof(path),"%s/catalog.json.tmp",dir);assert(!mkdir(path,0700));
    assert(!catalog_rename_checked(&now,"not saved",err,sizeof(err)));assert(!catalog_remove_checked(&now,err,sizeof(err)));assert(!rmdir(path));
    /* Existing symlink/hardlink scratch names are not followed or removed. */
    char marker[1024];snprintf(marker,sizeof(marker),"%s/download.pkg",dir);
    assert(!symlink("download.pkg",path));assert(!catalog_rename_checked(&now,"unsafe",err,sizeof(err)));assert(!catalog_remove_checked(&now,err,sizeof(err)));assert(!unlink(path));
    assert(!link(marker,path));assert(!catalog_rename_checked(&now,"unsafe",err,sizeof(err)));assert(!catalog_remove_checked(&now,err,sizeof(err)));assert(!unlink(path));
    catalog_init(dir);assert(catalog_get(0,&first) && !strcmp(first.name,now.name));
    assert(catalog_remove_checked(&first,err,sizeof(err)));assert(catalog_count()==1);
    /* Identity uses URL/name, not original row1: other remains editable after reorder. */
    assert(catalog_rename_checked(&other,"Outro nome",err,sizeof(err)));assert(catalog_get(0,&now) && !strcmp(now.url,other.url));
    assert(!catalog_remove_checked(&first,err,sizeof(err)));
    rename_job jobs[2]={{now,"Concurrent A",0},{now,"Concurrent B",0}};pthread_t threads[2];
    for(int i=0;i<2;i++)assert(!pthread_create(&threads[i],NULL,rename_thread,&jobs[i]));
    for(int i=0;i<2;i++)assert(!pthread_join(threads[i],NULL));
    assert(jobs[0].ok+jobs[1].ok==1);catalog_init(dir);assert(catalog_get(0,&now));
    /* Maximum valid byte length; non-ASCII existing names preserved by storage. */
    longname[127]=0;assert(catalog_rename_checked(&now,longname,err,sizeof(err)));assert(catalog_get(0,&now) && strlen(now.name)==127);
    assert(catalog_rename_checked(&now,"Aplicação própria",err,sizeof(err)));assert(catalog_get(0,&now));
    assert(catalog_remove_checked(&now,err,sizeof(err)));catalog_init(dir);assert(catalog_count()==0);
    for(int i=0;i<2;i++){snprintf(path,sizeof(path),"%s/%s",dir,i?"installed.pkg":"download.pkg");FILE *f=fopen(path,"rb");assert(f);char value[32]={0};assert(fread(value,1,sizeof(value)-1,f)==14);fclose(f);assert(!strcmp(value,"preserved-data"));unlink(path);}
    snprintf(path,sizeof(path),"%s/catalog.json",dir);FILE *f=fopen(path,"wb");assert(f);fputs("broken original",f);fclose(f);catalog_init(dir);
    assert(!catalog_rename_checked(&now,"refused",err,sizeof(err)));assert(!catalog_remove_checked(&now,err,sizeof(err)));
    char value[32]={0};f=fopen(path,"rb");assert(f);assert(fread(value,1,sizeof(value)-1,f)==15);fclose(f);assert(!strcmp(value,"broken original"));unlink(path);rmdir(dir);
}
int main(void)
{
    char dir[] = "/tmp/catalog-test.XXXXXX", file[1024], err[192] = "";
    assert(mkdtemp(dir));
    snprintf(file, sizeof(file), "%s/catalog.json", dir);
    catalog_init(dir);
    assert(catalog_count() == 0);
    assert(catalog_add("https://example.com/file.pkg", "Arquivo próprio", err, sizeof(err)));
    assert(catalog_count() == 1);
    assert(catalog_add("https://example.com/file.pkg", "Outro nome", err, sizeof(err)));
    assert(catalog_count() == 1);
    catalog_init(dir);
    catalog_entry_t e;
    assert(catalog_get(0, &e) && !strcmp(e.name, "Arquivo próprio"));
    const char *invalid[] = {
        NULL,
        "{}",
        "{\"items\":[{\"url\":\"https://example.com/good.pkg\"},{\"url\":\"javascript:x\"}]}",
        "{\"items\":[{\"url\":\"https://x\"} invalid]}",
        "{\"items\":[{\"url\":\"https://x\"},]}",
        "{\"items\":[",
        "{\"items\":[]} trailing"};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(*invalid); i++)
    {
        assert(!catalog_import(invalid[i], err, sizeof(err)));
        assert(catalog_count() == 1);
    }
    assert(!catalog_add("https://user:password@example.com/x", "", err, sizeof(err)));
    assert(!catalog_add("https://example.com/x\r\nHeader:x", "", err, sizeof(err)));
    assert(!catalog_add("file:///data/secret", "", err, sizeof(err)));
    jb_t b;
    jb_init(&b);
    jb_printf(&b, "{\"items\":[");
    for (int i = 0; i < 199; i++)
        jb_printf(&b, "%s{\"url\":\"https://example.com/%d.pkg\"}", i ? "," : "", i);
    jb_printf(&b, "]}");
    assert(catalog_import(b.buf, err, sizeof(err)) && catalog_count() == 200);
    jb_free(&b);
    assert(!catalog_add("https://example.com/overflow.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 200);
    catalog_init(dir);
    assert(catalog_count() == 200);
    assert(!catalog_get(200, &e));
    // A failed write must not alter the in-memory view or the previously saved file.
    char tmp[1040];
    snprintf(tmp, sizeof(tmp), "%s.tmp", file);
    assert(mkdir(tmp, 0700) == 0);
    assert(!catalog_add("https://example.com/file.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 200);
    rmdir(tmp);
    FILE *f = fopen(file, "wb");
    assert(f);
    fputs("broken existing data", f);
    fclose(f);
    catalog_init(dir);
    assert(!catalog_add("https://example.com/no-overwrite.pkg", "", err, sizeof(err)));
    char saved[40] = {0};
    f = fopen(file, "rb");
    assert(f);
    assert(fread(saved, 1, sizeof(saved) - 1, f) > 0);
    fclose(f);
    assert(!strcmp(saved, "broken existing data"));
    unlink(file);
    rmdir(dir);
    char absent[1024];
    snprintf(absent, sizeof(absent), "%s/missing", dir);
    catalog_init(absent);
    assert(!catalog_add("https://example.com/no-write.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 0);
    test_metadata_changes();
    puts("test_catalog: persistence, deduplication, invalid batch rollback, malformed input, URL validation, "
         "capacity, write refusal and corrupt-file preservation passed");
    return 0;
}
