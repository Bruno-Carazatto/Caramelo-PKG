#include "diagnostics.h"
#include "catalog.h"
#include "drives.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int malformed;
int catalog_count(void){return 2;}
void dl_state_json(jb_t *b){
    if(malformed){b->failed=1;return;}
    jb_printf(b,"\"downloads\":[{\"state\":\"done\",\"name\":\"SECRET-NAME\",\"url\":\"https://u:p@192.168.5.9/a?token=SECRET-TOKEN\",\"stored_path\":\"/home/private/SECRET-PATH\",\"error\":\"SECRET-ERROR\"},{\"state\":\"paused\",\"delete_pending\":true},{\"state\":\"failed\",\"cert_error\":true,\"page_error\":true},{\"state\":\"running\",\"insecure\":true},{\"state\":\"queued\"},{\"state\":\"SECRET-STATE\"}]");
}
void installer_json(jb_t *b){jb_printf(b,"{\"available\":true,\"busy\":false,\"state\":\"%s\",\"error_code\":\"%s\",\"error\":\"SECRET-ERROR\",\"package\":{\"title\":\"SECRET-TITLE\",\"path\":\"SECRET-PATH\"}}",malformed?"SECRET-STATE":"failed",malformed?"SECRET-CODE":"0x80990001");}
void native_display_json(jb_t *b){jb_printf(b,"\"native_ui\":{\"available\":true,\"video_error\":22,\"pad_error\":1,\"address\":\"SECRET-IP\"}");}
int drives_get(int i,drive_info_t *d){
    memset(d,0,sizeof(*d));if(i==2)return 0;d->present=d->mounted=1;d->free=5375524864LL;d->total=998211010560LL;d->error=2;d->test_error=1;d->boot.attempted=d->boot.passed=d->runtime.ready=1;
    snprintf(d->status,sizeof(d->status),"%s",i?"SECRET-STATUS":"available");snprintf(d->test,sizeof(d->test),"%s",i?"SECRET-TEST":"not_run");
    snprintf(d->path,sizeof(d->path),"SECRET-PATH");snprintf(d->name,sizeof(d->name),"SECRET-NAME");d->device=999999;return 1;
}
static void safe(const diagnostic_t *d){jb_t b;jb_init(&b);diagnostics_json(d,&b);assert(!b.failed);assert(!strstr(b.buf,"SECRET") && !strstr(b.buf,"192.168") && !strstr(b.buf,"/home/private") && !strstr(b.buf,"999999"));puts(b.buf);jb_free(&b);}
int main(void){
    diagnostic_t d;assert(diagnostics_collect(&d));assert(d.sources==2 && d.total==6 && d.done==1 && d.paused==1 && d.failed==1 && d.active==2 && d.other==1 && d.pending_delete==1 && d.cert_errors==1 && d.page_errors==1 && d.insecure_tasks==1);
    assert(d.native_available && d.video_error==22 && d.pad_error==1 && !strcmp(d.installer_error,"0x80990001"));assert(d.volumes[0].startup_passed && d.volumes[0].runtime_ready && !d.volumes[0].runtime_verified && d.volumes[0].free==5375524864LL && !strcmp(d.volumes[1].status,"unknown") && !d.volumes[2].available && d.volumes[2].free==-1);safe(&d);
    malformed=1;assert(!diagnostics_collect(&d));assert(!d.queue_available && !strcmp(d.installer_state,"unknown") && !strcmp(d.installer_error,"unavailable"));safe(&d);
    strcpy(d.installer_state,"SECRET-STATE");strcpy(d.installer_error,"SECRET-CODE");strcpy(d.volumes[0].status,"SECRET-STATUS");strcpy(d.volumes[0].write_test,"SECRET-TEST");safe(&d);
    puts("diagnostics: allowlist, secret omission, unknown states, missing snapshot, 64-bit capacity and codes passed");return 0;
}
