#include "diagnostics.h"
#include "catalog.h"
#include "dl.h"
#include "drives.h"
#include "installer.h"
#include "native_display.h"
#include "version.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *allowed(const char *value,const char *const *list)
{
    for(int i=0;list[i];i++)if(!strcmp(value,list[i]))return list[i];
    return "unknown";
}
static const char *const install_states[]={"idle","prepared","starting","registering","registered","running","verifying","system_reported","failed","cancelled","interrupted","expired",NULL};
static const char *const drive_states[]={"available","diagnostic_only","not_detected_at_start","not_connected","permission_denied","mount_unverified","read_only","unavailable",NULL};
static const char *const write_states[]={"not_run","passed","failed","not_passed",NULL};
static void error_code(const char *input,char *out,size_t n)
{
    int valid=strlen(input)==10 && input[0]=='0' && input[1]=='x';
    for(int i=2;valid && i<10;i++)if(!isxdigit((unsigned char)input[i]))valid=0;
    snprintf(out,n,"%s",valid?input:"unavailable");
}
int diagnostics_collect(diagnostic_t *out)
{
    memset(out,0,sizeof(*out));out->sources=catalog_count();
    snprintf(out->installer_state,sizeof(out->installer_state),"unknown");
    snprintf(out->installer_error,sizeof(out->installer_error),"unavailable");
    jb_t raw;jb_init(&raw);jb_printf(&raw,"{");dl_state_json(&raw);jb_printf(&raw,"}");
    if(!raw.failed && raw.buf){
        const char *array=json_get(raw.buf,"downloads"),*item;
        if(array && *array=='['){
            out->queue_available=1;
            while((array=json_next(array,&item))){
                char state[32]="";json_str(item,"state",state,sizeof(state));out->total++;
                if(!strcmp(state,"done"))out->done++;
                else if(!strcmp(state,"paused"))out->paused++;
                else if(!strcmp(state,"failed"))out->failed++;
                else if(!strcmp(state,"running") || !strcmp(state,"queued"))out->active++;
                else out->other++;
                out->pending_delete+=!!json_bool(item,"delete_pending",0);
                out->cert_errors+=!!json_bool(item,"cert_error",0);
                out->page_errors+=!!json_bool(item,"page_error",0);
                out->insecure_tasks+=!!json_bool(item,"insecure",0);
            }
        }
    }
    jb_free(&raw);jb_init(&raw);installer_json(&raw);
    if(!raw.failed && raw.buf){
        char state[64]="",error[64]="";out->installer_available=json_bool(raw.buf,"available",0);out->installer_busy=json_bool(raw.buf,"busy",0);
        json_str(raw.buf,"state",state,sizeof(state));json_str(raw.buf,"error_code",error,sizeof(error));
        snprintf(out->installer_state,sizeof(out->installer_state),"%s",allowed(state,install_states));
        error_code(error,out->installer_error,sizeof(out->installer_error));
    }
    jb_free(&raw);jb_init(&raw);jb_printf(&raw,"{");native_display_json(&raw);jb_printf(&raw,"}");
    if(!raw.failed && raw.buf){
        const char *ui=json_get(raw.buf,"native_ui");
        if(ui){out->native_available=json_bool(ui,"available",0);out->video_error=(int)json_num(ui,"video_error",0);out->pad_error=(int)json_num(ui,"pad_error",0);}
    }
    jb_free(&raw);
    for(int i=0;i<DIAGNOSTIC_VOLUMES;i++){
        drive_info_t source;memset(&source,0,sizeof(source));diagnostic_volume_t *v=&out->volumes[i];
        v->free=v->total=-1;v->read_only=-1;
        snprintf(v->status,sizeof(v->status),"unknown");snprintf(v->write_test,sizeof(v->write_test),"unknown");
        if(drives_get(i,&source)){
            v->available=1;v->present=source.present;v->mounted=source.mounted;v->read_only=source.read_only;
            v->free=source.free;v->total=source.total;v->error=source.error;v->write_error=source.test_error;
            v->startup_attempted=source.boot.attempted;v->startup_passed=source.boot.passed;v->startup_error=source.boot.error;
            v->runtime_ready=source.runtime.ready;v->runtime_verified=source.runtime.verified;
            snprintf(v->status,sizeof(v->status),"%s",allowed(source.status,drive_states));
            snprintf(v->write_test,sizeof(v->write_test),"%s",allowed(source.test,write_states));
        }
    }
    return out->queue_available;
}
void diagnostics_json(const diagnostic_t *s,jb_t *b)
{
    jb_printf(b,"{\"schema\":1,\"version\":\"%s\",\"build\":%d,\"platform\":\"%s\",\"sources\":%d,",PSDM_VERSION,PSDM_BUILD,
#ifdef PS4DM_ORBIS
              "ps4",
#else
              "host",
#endif
              s->sources);
    jb_printf(b,"\"queue\":{\"available\":%s,\"total\":%d,\"done\":%d,\"paused\":%d,\"failed\":%d,\"active\":%d,\"other\":%d,\"pending_delete\":%d,\"certificate_errors\":%d,\"page_errors\":%d,\"insecure_tasks\":%d},",s->queue_available?"true":"false",s->total,s->done,s->paused,s->failed,s->active,s->other,s->pending_delete,s->cert_errors,s->page_errors,s->insecure_tasks);
    jb_printf(b,"\"native_ui\":{\"available\":%s,\"video_error\":%d,\"pad_error\":%d},\"installer\":{\"available\":%s,\"busy\":%s,\"state\":",s->native_available?"true":"false",s->video_error,s->pad_error,s->installer_available?"true":"false",s->installer_busy?"true":"false");
    jb_str(b,allowed(s->installer_state,install_states));jb_printf(b,",\"error_code\":");char code[16];error_code(s->installer_error,code,sizeof(code));jb_str(b,code);jb_printf(b,"},\"storage\":[");
    for(int i=0;i<DIAGNOSTIC_VOLUMES;i++){
        const diagnostic_volume_t *v=&s->volumes[i];
        jb_printf(b,"%s{\"slot\":%d,\"available\":%s,\"present\":%s,\"mounted\":%s,\"read_only\":%d,\"free_bytes\":%lld,\"total_bytes\":%lld,\"errno\":%d,\"write_errno\":%d,\"status\":",i?",":"",i,v->available?"true":"false",v->present?"true":"false",v->mounted?"true":"false",v->read_only,v->free,v->total,v->error,v->write_error);
        jb_str(b,allowed(v->status,drive_states));jb_printf(b,",\"write_test\":");jb_str(b,allowed(v->write_test,write_states));jb_printf(b,",\"startup_attempted\":%s,\"startup_passed\":%s,\"startup_errno\":%d,\"runtime_ready\":%s,\"runtime_verified\":%s}",v->startup_attempted?"true":"false",v->startup_passed?"true":"false",v->startup_error,v->runtime_ready?"true":"false",v->runtime_verified?"true":"false");
    }
    jb_printf(b,"],\"privacy\":{\"mode\":\"allowlist_v1\",\"raw_logs_included\":false,\"automatic_upload\":false},\"limits\":[\"Read-only snapshot; not a new write or install test.\",\"No URLs, names, paths, addresses, credentials, raw logs or free-text errors.\",\"Sections captured separately; active tasks may change between reads.\"]}");
}
