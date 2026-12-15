#include "list_import.h"
#include "http.h"
#include "util.h"
#include "log.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static int state,busy,cancel_requested,received;
static http_conn_t *active;
static catalog_import_plan_t *plan;
static char message[192];
static int cancelled(void){pthread_mutex_lock(&mutex);int value=cancel_requested;pthread_mutex_unlock(&mutex);return value;}
static void *fetch(void *arg)
{
    char *url=arg,*body=malloc(LIST_IMPORT_LIMIT+1),error[192]="",final[HTTP_URL_MAX];
    http_info_t info;memset(&info,0,sizeof(info));http_conn_t *c=NULL;
    catalog_import_plan_t *next=NULL;int bytes=0;
    if(!body)snprintf(error,sizeof(error),"Sem memoria para consultar a lista.");
    else if(!cancelled()){
        c=http_get(url,-1,-1,0,NULL,url,&info,final,sizeof(final));
        if(!c)snprintf(error,sizeof(error),"%s",info.error[0]?info.error:"Nao foi possivel consultar a lista.");
        else{
            pthread_mutex_lock(&mutex);active=c;if(cancel_requested)http_abort(c);pthread_mutex_unlock(&mutex);
            if(info.status!=200 || info.page)snprintf(error,sizeof(error),"A fonte deve responder uma lista JSON completa (HTTP 200).");
            else if(info.length>LIST_IMPORT_LIMIT)snprintf(error,sizeof(error),"Lista maior que 64 KiB; nenhuma fonte foi adicionada.");
            else{
                while(!cancelled()){
                    int got=http_read(c,body+bytes,(size_t)(LIST_IMPORT_LIMIT+1-bytes));
                    if(got<0){snprintf(error,sizeof(error),"A leitura da lista falhou. Tente consultar novamente.");break;}
                    if(!got)break;
                    bytes+=got;pthread_mutex_lock(&mutex);received=bytes;pthread_mutex_unlock(&mutex);
                    if(bytes>LIST_IMPORT_LIMIT){snprintf(error,sizeof(error),"Lista maior que 64 KiB; nenhuma fonte foi adicionada.");break;}
                }
                if(!error[0] && !cancelled()){
                    if(!bytes || (info.length>=0 && info.length!=bytes) || memchr(body,0,(size_t)bytes))
                        snprintf(error,sizeof(error),"Lista vazia, incompleta ou com bytes invalidos.");
                    else{body[bytes]=0;next=catalog_import_preview(body,error,sizeof(error));}
                }
            }
            pthread_mutex_lock(&mutex);active=NULL;pthread_mutex_unlock(&mutex);http_close(c);
        }
    }
    free(body);free(url);
    pthread_mutex_lock(&mutex);
    if(cancel_requested){catalog_import_plan_free(next);state=LIST_IDLE;message[0]=0;}
    else if(!next){state=LIST_ERROR;snprintf(message,sizeof(message),"%s",error[0]?error:"Lista invalida; nenhuma fonte foi adicionada.");}
    else{plan=next;state=LIST_PREVIEW;message[0]=0;}
    busy=0;log_line("list-import: fetch finished state=%d bytes=%d",state,received);
    pthread_mutex_unlock(&mutex);return NULL;
}
int list_import_start(const char *url,char *err,size_t n)
{
    if(!catalog_url_valid(url)){snprintf(err,n,"Use uma URL HTTP ou HTTPS valida, sem usuario ou senha.");return 0;}
    char *copy=strdup(url);if(!copy){snprintf(err,n,"Sem memoria para consultar a lista.");return 0;}
    pthread_mutex_lock(&mutex);
    if(busy){pthread_mutex_unlock(&mutex);free(copy);snprintf(err,n,"A consulta anterior ainda esta terminando. Aguarde.");return 0;}
    catalog_import_plan_free(plan);plan=NULL;state=LIST_FETCHING;busy=1;cancel_requested=received=0;message[0]=0;
    pthread_t thread;
    if(!thread_start(&thread,fetch,copy,"list import")){
        busy=0;state=LIST_ERROR;snprintf(message,sizeof(message),"Nao foi possivel iniciar a consulta.");snprintf(err,n,"%s",message);free(copy);pthread_mutex_unlock(&mutex);return 0;
    }
    pthread_detach(thread);log_line("list-import: fetch requested");pthread_mutex_unlock(&mutex);return 1;
}
void list_import_cancel(void)
{
    pthread_mutex_lock(&mutex);cancel_requested=1;
    if(active)http_abort(active);
    if(busy)state=LIST_CANCELLING;
    else{catalog_import_plan_free(plan);plan=NULL;state=LIST_IDLE;message[0]=0;}
    pthread_mutex_unlock(&mutex);
}
void list_import_snapshot(list_import_view_t *out,int first)
{
    memset(out,0,sizeof(*out));pthread_mutex_lock(&mutex);
    out->state=state;out->busy=busy;out->bytes=received;snprintf(out->message,sizeof(out->message),"%s",message);
    catalog_import_plan_counts(plan,&out->added,&out->duplicates,&out->total);
    if(first<0)first=0;
    if(first>=out->added)first=out->added?out->added-1:0;
    out->first=first;
    for(int i=0;i<LIST_IMPORT_ROWS;i++){
        catalog_entry_t entry;if(!catalog_import_plan_entry(plan,first+i,&entry))break;
        snprintf(out->names[i],sizeof(out->names[i]),"%s",entry.name);
        http_url_for_log(entry.url,out->links[i],sizeof(out->links[i]));out->visible++;
    }
    pthread_mutex_unlock(&mutex);
}
int list_import_confirm(char *err,size_t n)
{
    pthread_mutex_lock(&mutex);int ok=0;
    if(busy || state!=LIST_PREVIEW || !plan)snprintf(err,n,"Consulte e revise a lista antes de importar.");
    else{
        ok=catalog_import_plan_commit(plan,err,n);catalog_import_plan_free(plan);plan=NULL;
        state=ok?LIST_DONE:LIST_ERROR;snprintf(message,sizeof(message),"%s",ok?"Lista importada. Nenhum download foi iniciado.":err);
        log_line("list-import: confirm accepted=%d",ok);
    }
    pthread_mutex_unlock(&mutex);return ok;
}
