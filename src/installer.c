#include "installer.h"
#include "install_backend.h"
#include "dl.h"
#include "pkg_http.h"
#include "util.h"
#include "log.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static struct {
 dl_pkg_source_t *source;pkg_info_t info;
 int download,task,busy,cancel,thread_started,worker_done,system_exists,registered,interrupted,resolved,info_valid;
 int error_code;char state[32],error[192],token[64],journal[4096],url[192];
 long long expires;unsigned sequence;install_progress_t progress;pthread_t thread;
} job={.task=-1,.state="idle"};
int installer_available(void){return install_backend_available();}
/* Durable intent before registration; durable task identity before starting transfer.
 * Restart never silently retries/registers or operates on a task based on ID alone. */
static int journal(void)
{
 if(!job.journal[0])return 0;
 char temporary[4120];snprintf(temporary,sizeof(temporary),"%s.tmp",job.journal);
 jb_t b;jb_init(&b);jb_printf(&b,"{\"download_id\":%d,\"task_id\":%d,\"state\":",job.download,job.task);jb_str(&b,job.state);
 jb_printf(&b,",\"title_id\":");jb_str(&b,job.info.title_id);jb_printf(&b,",\"content_id\":");jb_str(&b,job.info.content_id);jb_printf(&b,",\"resolved\":%s}",job.resolved?"true":"false");
 int fd=open(temporary,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);int ok=fd>=0&&!b.failed;
 size_t off=0;while(ok&&off<b.len){ssize_t n=write(fd,b.buf+off,b.len-off);if(n<=0){ok=0;break;}off+=(size_t)n;}
 if(fd>=0){if(fsync(fd))ok=0;if(close(fd))ok=0;}
 if(ok && rename(temporary,job.journal))ok=0;
 if(!ok)unlink(temporary);
 jb_free(&b);return ok;
}
static void fail(const char *stage,int code)
{
 job.error_code=code;snprintf(job.error,sizeof(job.error),"%s (0x%08x)",stage,(unsigned)code);snprintf(job.state,sizeof(job.state),"failed");
 log_line("installer: %s task=%d",job.error,job.task);
}
static void release_source(void)
{
 pkg_http_stop();dl_pkg_source_release(job.source);job.source=NULL;job.token[0]=0;
}
void installer_init(const char *state_dir)
{
 pthread_mutex_lock(&lock);snprintf(job.journal,sizeof(job.journal),"%s/install-task.json",state_dir);
 errno=0;FILE *f=fopen(job.journal,"r");if(!f && errno!=ENOENT){job.interrupted=1;snprintf(job.state,sizeof(job.state),"interrupted");snprintf(job.error,sizeof(job.error),"Nao foi possivel consultar o registro anterior; nova instalacao bloqueada.");}
 if(f){char data[2048];size_t n=fread(data,1,sizeof(data)-1,f);fclose(f);data[n]=0;
  char state[32]="";json_str(data,"state",state,sizeof(state));
  /* Keep previous identity visible for manual system inspection after interruption. */
  if(!json_bool(data,"resolved",0)){
   job.task=(int)json_num(data,"task_id",-1);job.download=(int)json_num(data,"download_id",0);
   json_str(data,"title_id",job.info.title_id,sizeof(job.info.title_id));json_str(data,"content_id",job.info.content_id,sizeof(job.info.content_id));
   job.interrupted=1;snprintf(job.state,sizeof(job.state),"interrupted");snprintf(job.error,sizeof(job.error),"Instalacao anterior interrompida. Confira a tarefa no sistema PS4 antes de nova tentativa.");
   pkg_info_t info;char error[192];job.source=dl_pkg_source_acquire(job.download,&info,error,sizeof(error));
   if(job.source){if(strcmp(info.content_id,job.info.content_id)||strcmp(info.title_id,job.info.title_id)){dl_pkg_source_release(job.source);job.source=NULL;}else {job.info=info;job.info_valid=1;}}
  }
 }
 pthread_mutex_unlock(&lock);
}
int installer_prepare(int id,jb_t *out,char *err,size_t n)
{
 pthread_mutex_lock(&lock);
 if(!installer_available() || job.busy || job.thread_started || job.registered || job.interrupted){snprintf(err,n,"Instalador indisponivel, ocupado ou com tarefa anterior nesta abertura.");goto refused;}
 release_source();job.task=-1;job.resolved=0;job.info_valid=0;snprintf(job.state,sizeof(job.state),"idle");job.source=dl_pkg_source_acquire(id,&job.info,err,n);if(!job.source)goto refused;
 /* First candidate: base applications only, no auto-overwrite, patches/DLC, or self replacement. */
 if(job.info.is_self || job.info.is_patch || job.info.content_type!=0x1a || strcmp(job.info.category,"gd")){
  snprintf(err,n,"Este candidato aceita apenas aplicativo base novo; atualizacoes, DLC e o proprio Caramelo estao bloqueados.");release_source();goto refused;
 }
 job.info_valid=1;job.download=id;job.expires=now_ms()+300000;job.error[0]=0;job.error_code=0;
 snprintf(job.token,sizeof(job.token),"%u-%lld-%d",++job.sequence,now_ms(),id);snprintf(job.state,sizeof(job.state),"prepared");
 jb_printf(out,"{\"ok\":true,\"confirmation\":");jb_str(out,job.token);jb_printf(out,",\"expires_in_seconds\":300,\"package\":");pkg_info_json(&job.info,out);jb_printf(out,"}");
 pthread_mutex_unlock(&lock);return 1;
refused:
 pthread_mutex_unlock(&lock);return 0;
}
static void *run(void *unused)
{
 (void)unused;pthread_mutex_lock(&lock);int user=-1,r=install_backend_open(&user);
 if(r){fail("Inicializacao dos servicos",r);goto finish;}
 int exists=0;r=install_backend_exists(job.info.title_id,&exists);
 if(r||exists){fail(exists?"Titulo ja instalado; substituicao bloqueada":"Consulta do titulo",r?r:-1);goto finish;}
 if(!pkg_http_start(job.source,job.info.size,job.url,sizeof(job.url))){fail("Servidor local do PKG",-1);goto finish;}
 snprintf(job.state,sizeof(job.state),"registering");
 if(!journal()){fail("Registro local da intencao",-1);goto finish;}
 install_params_t p={.user_id=user,.entitlement=5,.id=job.info.content_id,.url=job.url,.name=job.info.title,.icon="",.options=0x10000,.scenario="0",.type="PS4GD",.subtype="",.size=job.info.size};
 r=install_backend_register(&p,&job.task);
 if(r || job.task<0){job.task=-1;fail("Registro BGFT",r?r:-1);goto finish;}
 job.registered=1;log_line("installer: registered own task=%d title=%s bytes=%llu",job.task,job.info.title_id,(unsigned long long)job.info.size);
 snprintf(job.state,sizeof(job.state),"registered");
 if(!journal()){fail("Persistencia da tarefa; inicio recusado",-1);goto abort_task;}
 r=install_backend_start(job.task);if(r){fail("Inicio BGFT",r);goto abort_task;}
 snprintf(job.state,sizeof(job.state),"running");journal();
 while(!job.cancel){
  install_progress_t progress={0};r=install_backend_progress(job.task,&progress);
  if(r||progress.error){fail("Progresso BGFT",r?r:progress.error);goto abort_task;}
  job.progress=progress;
  /* Do not turn registration or 100% bytes alone into installation success. */
  if(progress.length && progress.transferred>=progress.length && progress.length_total && progress.transferred_total>=progress.length_total){
   r=install_backend_exists(job.info.title_id,&exists);if(r){fail("Confirmacao do titulo pelo sistema",r);goto abort_task;}
   if(exists){job.resolved=1;job.system_exists=1;snprintf(job.state,sizeof(job.state),"system_reported");journal();goto finish;}
   snprintf(job.state,sizeof(job.state),"verifying");
  }
  pthread_mutex_unlock(&lock);sleep_ms(500);pthread_mutex_lock(&lock);
 }
 snprintf(job.state,sizeof(job.state),"cancelled");
abort_task:
 r=install_backend_stop(job.task);int unreg=r?r:install_backend_unregister(job.task);
 log_line("installer: stop/unregister own task=%d stop=0x%08x unregister=0x%08x",job.task,(unsigned)r,(unsigned)unreg);
 if(r||unreg){fail("Parada da tarefa nao confirmada; preserve o app aberto e confira o sistema",r?r:unreg);job.busy=1;job.worker_done=1;journal();pthread_mutex_unlock(&lock);return NULL;}
finish:
 if(!job.registered || !strcmp(job.state,"cancelled") || !strcmp(job.state,"failed"))job.resolved=1;
 install_backend_close();
 /* Preserve the source after OS reports the title until normal application shutdown.
  * This avoids assuming that progress proves the last HTTP reader finished. */
 if(!job.system_exists)release_source();
 job.busy=0;job.worker_done=1;journal();pthread_mutex_unlock(&lock);return NULL;
}
int installer_confirm(int id,const char *confirmation,char *err,size_t n)
{
 pthread_mutex_lock(&lock);
 if(!installer_available() || job.busy || job.thread_started || job.registered || job.interrupted || !job.source || strcmp(job.state,"prepared") || !confirmation || strcmp(job.token,confirmation) || job.download!=id){snprintf(err,n,"Confirme novamente o pacote analisado.");goto refused;}
 if(now_ms()>job.expires){release_source();snprintf(job.state,sizeof(job.state),"expired");snprintf(err,n,"Confirmacao expirada. Analise novamente.");goto refused;}
 pkg_info_t again;
 if(!pkg_inspect(dl_pkg_source_read,job.source,(long long)job.info.size,&again,err,n) || memcmp(&again,&job.info,sizeof(again))){release_source();snprintf(job.state,sizeof(job.state),"failed");snprintf(err,n,"Arquivo mudou desde a confirmacao.");goto refused;}
 job.token[0]=0;job.busy=1;job.cancel=0;snprintf(job.state,sizeof(job.state),"starting");
 if(!thread_start(&job.thread,run,NULL,"installer")){job.busy=0;release_source();fail("Thread de instalacao",-1);snprintf(err,n,"Nao foi possivel iniciar o instalador.");goto refused;}
 job.thread_started=1;pthread_mutex_unlock(&lock);return 1;
refused:
 pthread_mutex_unlock(&lock);return 0;
}
int installer_discard(const char *confirmation)
{
 pthread_mutex_lock(&lock);int ok=!strcmp(job.state,"prepared") && confirmation && !strcmp(confirmation,job.token);
 if(ok){release_source();snprintf(job.state,sizeof(job.state),"idle");}
 pthread_mutex_unlock(&lock);return ok;
}
static int cancel_locked(char *err,size_t n)
{
 if(job.interrupted || (job.busy&&job.worker_done)){snprintf(err,n,"Confira/cancele a tarefa diretamente no PS4; estado interrompido ou parada recusada.");return 0;}
 if(job.busy){job.cancel=1;return 1;}
 if(!strcmp(job.state,"prepared")){release_source();snprintf(job.state,sizeof(job.state),"idle");return 1;}
 snprintf(err,n,"Nenhuma instalacao ativa para cancelar.");return 0;
}
int installer_cancel(char *err,size_t n)
{
 pthread_mutex_lock(&lock);int ok=cancel_locked(err,n);pthread_mutex_unlock(&lock);return ok;
}
int installer_cancel_if(int id,int task,char *err,size_t n)
{
 pthread_mutex_lock(&lock);int ok=0;
 if(job.download!=id || job.task!=task)snprintf(err,n,"A tarefa mudou; confira o estado antes de cancelar.");
 else ok=cancel_locked(err,n);
 pthread_mutex_unlock(&lock);return ok;
}
int installer_acknowledge(void)
{
 pthread_mutex_lock(&lock);
 if(!job.interrupted){pthread_mutex_unlock(&lock);return 0;}
 /* Explicit user statement after checking/cancelling the old task in the PS4 UI.
  * Never stop/unregister a persisted numeric ID without OS ownership verification. */
 job.resolved=1;snprintf(job.state,sizeof(job.state),"manually_checked");
 if(!journal()){job.resolved=0;snprintf(job.state,sizeof(job.state),"interrupted");pthread_mutex_unlock(&lock);return 0;}
 log_line("installer: user acknowledged checking previous task=%d title=%s in PS4 system UI",job.task,job.info.title_id);
 release_source();job.interrupted=0;job.task=-1;job.error[0]=0;snprintf(job.state,sizeof(job.state),"idle");
 pthread_mutex_unlock(&lock);return 1;
}
int installer_busy(void){pthread_mutex_lock(&lock);int busy=job.busy;pthread_mutex_unlock(&lock);return busy;}
static void json_locked(jb_t *out)
{
 if(!strcmp(job.state,"prepared")&&now_ms()>job.expires){release_source();snprintf(job.state,sizeof(job.state),"expired");}
 jb_printf(out,"{\"available\":%s,\"busy\":%s,\"state\":",installer_available()?"true":"false",job.busy?"true":"false");jb_str(out,job.state);
 jb_printf(out,",\"download_id\":%d,\"task_id\":%d,\"error\":",job.download,job.task);jb_str(out,job.error);
 jb_printf(out,",\"error_code\":\"0x%08x\",\"system_exists\":%s,\"progress\":{\"bits\":%u,\"bytes\":%llu,\"total\":%llu,\"bytes_total\":%llu,\"length_total\":%llu,\"preparing_percent\":%d,\"local_copy_percent\":%d},\"package\":",(unsigned)job.error_code,job.system_exists?"true":"false",job.progress.bits,(unsigned long long)job.progress.transferred,(unsigned long long)job.progress.length,(unsigned long long)job.progress.transferred_total,(unsigned long long)job.progress.length_total,job.progress.preparing,job.progress.local_copy);
 if(job.info_valid)pkg_info_json(&job.info,out);else jb_printf(out,"null");jb_printf(out,"}");
}
void installer_json(jb_t *out)
{
 pthread_mutex_lock(&lock);json_locked(out);pthread_mutex_unlock(&lock);
}
int installer_try_json(jb_t *out)
{
 if(pthread_mutex_trylock(&lock)!=0)return 0;
 json_locked(out);pthread_mutex_unlock(&lock);return !out->failed;
}
void installer_shutdown(void)
{
 pthread_mutex_lock(&lock);job.cancel=1;int join=job.thread_started;pthread_mutex_unlock(&lock);
 if(join)pthread_join(job.thread,NULL);
 pthread_mutex_lock(&lock);release_source();install_backend_close();pthread_mutex_unlock(&lock);
}
