#include "installer.h"
#include "install_backend.h"
#include "install_probe.h"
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
 int error_code,cancel_transfer_stopped,title_checked,title_present,title_check_error;char state[32],error[192],token[64],journal[4096],url[192];
 long long expires;unsigned sequence;install_progress_t progress;pthread_t thread;
} job={.task=-1,.state="idle"};
static struct {
 dl_pkg_source_t *source;pkg_info_t info;
 int download,review,running,checked,present,uninstall_called,error_code,journal_warning;
 long long expires;char state[32],message[256],token[80],journal[4096],previous_state[32];
} test_cleanup={.state="idle"};
static void test_cleanup_release(void)
{
 dl_pkg_source_release(test_cleanup.source);test_cleanup.source=NULL;
 test_cleanup.review=0;test_cleanup.token[0]=0;
}
static int test_cleanup_journal(void)
{
 char temp[4120];snprintf(temp,sizeof(temp),"%s.tmp",test_cleanup.journal);
 jb_t b;jb_init(&b);jb_printf(&b,"{\"title_id\":\"CRML00003\",\"download_id\":%d,\"state\":",test_cleanup.download);jb_str(&b,test_cleanup.state);
 jb_printf(&b,",\"title_checked\":%s,\"title_present\":%s,\"uninstall_called\":%s,\"error_code\":%d}",test_cleanup.checked?"true":"false",test_cleanup.present?"true":"false",test_cleanup.uninstall_called?"true":"false",test_cleanup.error_code);
 int fd=open(temp,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600),ok=fd>=0&&!b.failed;size_t off=0;
 while(ok&&off<b.len){ssize_t w=write(fd,b.buf+off,b.len-off);if(w<=0)ok=0;else off+=(size_t)w;}
 if(fd>=0){if(fsync(fd))ok=0;if(close(fd))ok=0;}
 if(ok&&rename(temp,test_cleanup.journal))ok=0;
 if(!ok)unlink(temp);
 jb_free(&b);return ok;
}
static int test_fixture(const pkg_info_t *p)
{
 return !strcmp(p->title_id,"CRML00003") && !strcmp(p->content_id,"IV0000-CRML00003_00-CARAMELOCANCEL01") &&
  !strcmp(p->title,"Caramelo - Teste de cancelamento") && !strcmp(p->app_version,"1.00") &&
  !strcmp(p->category,"gd") && p->content_type==0x1a && p->size==539885568 && !p->is_patch && !p->is_self;
}
static int test_cleanup_allowed(char *err,size_t n)
{
 if(!installer_available() || job.busy || job.interrupted || job.source || (job.thread_started&&!job.worker_done) || (job.registered&&!job.resolved)){
  snprintf(err,n,"Encerre e confira a instalacao anterior; reabra o Caramelo antes desta limpeza.");return 0;
 }
 return 1;
}
int installer_available(void){return install_backend_available();}
/* Durable intent before registration; durable task identity before starting transfer.
 * Restart never silently retries/registers or operates on a task based on ID alone. */
static int journal(void)
{
 if(!job.journal[0])return 0;
 char temporary[4120];snprintf(temporary,sizeof(temporary),"%s.tmp",job.journal);
 jb_t b;jb_init(&b);jb_printf(&b,"{\"download_id\":%d,\"task_id\":%d,\"state\":",job.download,job.task);jb_str(&b,job.state);
 jb_printf(&b,",\"cancel_transfer_stopped\":%s,\"title_checked\":%s,\"title_present\":%s,\"title_check_error\":%d",job.cancel_transfer_stopped?"true":"false",job.title_checked?"true":"false",job.title_present?"true":"false",job.title_check_error);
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
static int check_title(const char *stage,int *exists)
{
 *exists=0;int r=install_backend_exists(job.info.title_id,exists);
 job.title_checked=!r;job.title_present=!r && !!*exists;job.title_check_error=r;
 log_line("installer: title check stage=%s title=%s result=0x%08x present=%d",stage,job.info.title_id,(unsigned)r,r?-1:!!*exists);return r;
}
static void release_source(void)
{
 pkg_http_stop();dl_pkg_source_release(job.source);job.source=NULL;job.token[0]=0;
}
void installer_init(const char *state_dir)
{
 pthread_mutex_lock(&lock);snprintf(test_cleanup.journal,sizeof(test_cleanup.journal),"%s/test-title-cleanup.json",state_dir);snprintf(job.journal,sizeof(job.journal),"%s/install-task.json",state_dir);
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
 if(!installer_available() || job.busy || job.thread_started || job.registered || job.interrupted || test_cleanup.review || test_cleanup.running){snprintf(err,n,"Instalador indisponivel, ocupado ou com tarefa anterior nesta abertura.");goto refused;}
 release_source();job.task=-1;job.resolved=0;job.info_valid=0;job.cancel_transfer_stopped=job.title_checked=job.title_present=job.title_check_error=0;snprintf(job.state,sizeof(job.state),"idle");job.source=dl_pkg_source_acquire(id,&job.info,err,n);if(!job.source)goto refused;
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
 int exists=0;r=check_title("before_install",&exists);
 if(r||exists){fail(exists?"Titulo registrado no PS4 (instalado ou incompleto); substituicao bloqueada":"Consulta do titulo",r?r:-1);goto finish;}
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
   r=check_title("after_transfer",&exists);if(r){fail("Confirmacao do titulo pelo sistema",r);goto abort_task;}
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
 if(!strcmp(job.state,"cancelled")){
  job.cancel_transfer_stopped=1;r=check_title("after_cancel",&exists);
  if(r){snprintf(job.state,sizeof(job.state),"cancelled_unverified");job.error_code=r;snprintf(job.error,sizeof(job.error),"Transferencia encerrada; consulta do registro do titulo falhou (0x%08x).",(unsigned)r);}
  else if(exists)snprintf(job.state,sizeof(job.state),"cancelled_pending_cleanup");
 }
finish:
 if(!job.registered || job.cancel_transfer_stopped || !strcmp(job.state,"failed"))job.resolved=1;
 install_backend_close();
 /* Preserve the source after OS reports the title until normal application shutdown.
  * This avoids assuming that progress proves the last HTTP reader finished. */
 if(!job.system_exists)release_source();
 job.busy=0;job.worker_done=1;journal();
 if(job.cancel_transfer_stopped){
  if(!strcmp(job.state,"cancelled") && job.title_checked && !job.title_present)
   notify_ps5("Caramelo: cancelamento concluido. O PS4 nao informa registro do titulo. Pacote preservado.");
  else if(job.title_checked && job.title_present)
   notify_ps5("Caramelo: transferencia encerrada, mas o titulo continua registrado no PS4. Confira o icone do teste.");
  else notify_ps5("Caramelo: transferencia encerrada; conferencia do registro do titulo pendente. Consulte o relatorio.");
 }
 pthread_mutex_unlock(&lock);return NULL;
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
 if(test_cleanup.running){snprintf(err,n,"Remocao do teste em andamento. Aguarde o resultado.");return 0;}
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
int installer_query_titles(const char titles[][10],int count,int *present,int *errors,int *term_error,char *err,size_t n)
{
 if(pthread_mutex_trylock(&lock)!=0){snprintf(err,n,"Instalador ocupado; tente novamente depois.");return 0;}
 int ok=0;
 if(!installer_available() || job.busy || job.source || job.thread_started || job.registered || job.interrupted || test_cleanup.review || test_cleanup.running){
  snprintf(err,n,"Consulta indisponivel com instalacao/revisao pendente; volte ou reabra o Caramelo.");
 }else{
  ok=install_probe_query_titles(titles,count,present,errors,term_error);
  if(!ok)snprintf(err,n,"Nao foi possivel consultar AppInstUtil nesta abertura.");
 }
 pthread_mutex_unlock(&lock);return ok;
}
int installer_busy(void){pthread_mutex_lock(&lock);int busy=job.busy;pthread_mutex_unlock(&lock);return busy;}
int installer_test_cleanup_prepare(int id,jb_t *out,char *err,size_t n)
{
 pthread_mutex_lock(&lock);int ok=0;
 if(!test_cleanup_allowed(err,n))goto done;
 test_cleanup_release();test_cleanup.checked=test_cleanup.present=test_cleanup.uninstall_called=test_cleanup.error_code=test_cleanup.journal_warning=0;
 test_cleanup.message[0]=0;test_cleanup.download=id;
 test_cleanup.source=dl_pkg_source_acquire(id,&test_cleanup.info,err,n);
 if(!test_cleanup.source)goto done;
 if(!test_fixture(&test_cleanup.info)){snprintf(err,n,"Remocao limitada ao nosso teste CRML00003/1.00. Outro titulo foi recusado.");test_cleanup_release();goto done;}
 test_cleanup.review=1;test_cleanup.expires=now_ms()+300000;
 snprintf(test_cleanup.token,sizeof(test_cleanup.token),"test-cleanup-%u-%lld-%d",++job.sequence,now_ms(),id);
 snprintf(test_cleanup.state,sizeof(test_cleanup.state),"review");
 jb_printf(out,"{\"confirmation\":");jb_str(out,test_cleanup.token);jb_printf(out,",\"download_id\":%d,\"package\":",id);pkg_info_json(&test_cleanup.info,out);jb_printf(out,"}");ok=!out->failed;
 if(!ok)test_cleanup_release();
 log_line("test-title-cleanup: review download=%d allowed=%d",id,ok);
done:
 pthread_mutex_unlock(&lock);return ok;
}
int installer_test_cleanup_discard(const char *token)
{
 pthread_mutex_lock(&lock);int ok=test_cleanup.review && token && !strcmp(token,test_cleanup.token);
 if(ok){test_cleanup_release();snprintf(test_cleanup.state,sizeof(test_cleanup.state),"idle");}
 pthread_mutex_unlock(&lock);return ok;
}
static void *run_test_cleanup(void *unused)
{
 (void)unused;pthread_mutex_lock(&lock);int user=-1,r=install_backend_open(&user),exists=0;
 if(r){snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Servicos de remocao indisponiveis (0x%08x).",(unsigned)r);goto failed;}
 /* Fixed literal only; neither the caller nor the package supplies this target. */
 r=install_backend_exists("CRML00003",&exists);
 test_cleanup.checked=!r;test_cleanup.present=!r&&!!exists;
 log_line("test-title-cleanup: before title=CRML00003 result=0x%08x present=%d",(unsigned)r,r?-1:!!exists);
 if(r){snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Consulta previa falhou (0x%08x). Nenhuma remocao executada.",(unsigned)r);goto failed;}
 if(exists){
  /* Durably record confirmed intent immediately before invoking the OS API. */
  snprintf(test_cleanup.state,sizeof(test_cleanup.state),"removing");
  if(!test_cleanup_journal()){r=-1;snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Intencao nao gravada; remocao recusada.");goto failed;}
  test_cleanup.uninstall_called=1;r=install_backend_remove_test_title();
  log_line("test-title-cleanup: uninstall title=CRML00003 result=0x%08x",(unsigned)r);
  if(r){snprintf(test_cleanup.message,sizeof(test_cleanup.message),"PS4 recusou a remocao (0x%08x). Confira o icone do teste.",(unsigned)r);goto failed;}
  for(int i=0;i<20;i++){
   r=install_backend_exists("CRML00003",&exists);test_cleanup.checked=!r;test_cleanup.present=!r&&!!exists;
   if(r || !exists)break;
   sleep_ms(100);
  }
  log_line("test-title-cleanup: after title=CRML00003 result=0x%08x present=%d",(unsigned)r,r?-1:!!exists);
  if(r){snprintf(test_cleanup.state,sizeof(test_cleanup.state),"unverified");snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Remocao solicitada; consulta final falhou (0x%08x).",(unsigned)r);goto finish;}
  if(exists){snprintf(test_cleanup.state,sizeof(test_cleanup.state),"pending");snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Remocao solicitada; PS4 ainda informa o titulo. Confira o menu do console.");goto finish;}
 }
 snprintf(test_cleanup.state,sizeof(test_cleanup.state),"done");
 snprintf(test_cleanup.message,sizeof(test_cleanup.message),"%s",test_cleanup.uninstall_called?"PS4 confirmou titulo de teste ausente. Pacote baixado preservado.":"Titulo ja estava ausente. Nenhuma desinstalacao foi necessaria.");goto finish;
failed:
 snprintf(test_cleanup.state,sizeof(test_cleanup.state),"failed");
finish:
 test_cleanup.error_code=r;install_backend_close();test_cleanup_release();
 test_cleanup.running=0;job.busy=0;job.worker_done=1;snprintf(job.state,sizeof(job.state),"%s",test_cleanup.previous_state);
 if(!strcmp(job.info.title_id,"CRML00003") && job.cancel_transfer_stopped && test_cleanup.checked){
  job.title_checked=1;job.title_present=test_cleanup.present;job.title_check_error=0;
  if(!test_cleanup.present && !r){snprintf(job.state,sizeof(job.state),"cancelled");job.error[0]=0;job.error_code=0;journal();}
 }
 if(!test_cleanup_journal())test_cleanup.journal_warning=1;
 notify_ps5("Caramelo: %s",test_cleanup.message);
 pthread_mutex_unlock(&lock);return NULL;
}
int installer_test_cleanup_confirm(int id,const char *token,int consent,char *err,size_t n)
{
 pthread_mutex_lock(&lock);int ok=0;pkg_info_t again;
 if(!consent || !test_cleanup.review || !token || strcmp(token,test_cleanup.token) || id!=test_cleanup.download){snprintf(err,n,"Confira o teste e confirme separadamente sua remocao.");goto done;}
 if(!test_cleanup_allowed(err,n))goto done;
 if(now_ms()>test_cleanup.expires){test_cleanup_release();snprintf(err,n,"Confirmacao expirada. Abra a revisao novamente.");goto done;}
 if(!test_cleanup.source || !pkg_inspect(dl_pkg_source_read,test_cleanup.source,(long long)test_cleanup.info.size,&again,err,n) || !test_fixture(&again) || memcmp(&again,&test_cleanup.info,sizeof(again))){test_cleanup_release();snprintf(err,n,"Origem do teste mudou; remocao recusada.");goto done;}
 snprintf(test_cleanup.state,sizeof(test_cleanup.state),"requested");
 if(!test_cleanup_journal()){snprintf(err,n,"Nao foi possivel salvar a intencao; nenhuma remocao iniciada.");goto done;}
 /* Completed installer workers have released lock and need no further lock to return. */
 if(job.thread_started){pthread_join(job.thread,NULL);job.thread_started=0;}
 snprintf(test_cleanup.previous_state,sizeof(test_cleanup.previous_state),"%s",job.state);
 test_cleanup.review=0;test_cleanup.token[0]=0;test_cleanup.running=1;job.busy=1;job.worker_done=0;
 snprintf(job.state,sizeof(job.state),"test_cleanup_running");snprintf(test_cleanup.state,sizeof(test_cleanup.state),"running");
 if(!thread_start(&job.thread,run_test_cleanup,NULL,"test-title-cleanup")){
  job.busy=0;job.worker_done=1;test_cleanup.running=0;snprintf(job.state,sizeof(job.state),"%s",test_cleanup.previous_state);
  snprintf(test_cleanup.state,sizeof(test_cleanup.state),"failed");snprintf(test_cleanup.message,sizeof(test_cleanup.message),"Nao foi possivel iniciar a remocao.");test_cleanup_release();test_cleanup_journal();snprintf(err,n,"Nao foi possivel iniciar a remocao.");goto done;
 }
 job.thread_started=1;ok=1;log_line("test-title-cleanup: confirmed download=%d title=CRML00003",id);
done:
 pthread_mutex_unlock(&lock);return ok;
}
static void json_locked(jb_t *out)
{
 if(test_cleanup.review && now_ms()>test_cleanup.expires){test_cleanup_release();snprintf(test_cleanup.state,sizeof(test_cleanup.state),"expired");}
 if(!strcmp(job.state,"prepared")&&now_ms()>job.expires){release_source();snprintf(job.state,sizeof(job.state),"expired");}
 jb_printf(out,"{\"available\":%s,\"busy\":%s,\"state\":",installer_available()?"true":"false",job.busy?"true":"false");jb_str(out,job.state);
 jb_printf(out,",\"cancel_transfer_stopped\":%s,\"title_checked\":%s,\"title_present\":%s,\"title_check_error\":\"0x%08x\"",job.cancel_transfer_stopped?"true":"false",job.title_checked?"true":"false",job.title_present?"true":"false",(unsigned)job.title_check_error);
 jb_printf(out,",\"cancel_requested\":%s,\"download_id\":%d,\"task_id\":%d,\"error\":",job.cancel&&job.busy?"true":"false",job.download,job.task);jb_str(out,job.error);
 jb_printf(out,",\"error_code\":\"0x%08x\",\"system_exists\":%s,\"progress\":{\"bits\":%u,\"bytes\":%llu,\"total\":%llu,\"bytes_total\":%llu,\"length_total\":%llu,\"preparing_percent\":%d,\"local_copy_percent\":%d},\"package\":",(unsigned)job.error_code,job.system_exists?"true":"false",job.progress.bits,(unsigned long long)job.progress.transferred,(unsigned long long)job.progress.length,(unsigned long long)job.progress.transferred_total,(unsigned long long)job.progress.length_total,job.progress.preparing,job.progress.local_copy);
 if(job.info_valid)pkg_info_json(&job.info,out);else jb_printf(out,"null");
 jb_printf(out,",\"test_title_cleanup\":{\"state\":");jb_str(out,test_cleanup.state);
 jb_printf(out,",\"download_id\":%d,\"title_id\":\"CRML00003\",\"running\":%s,\"title_checked\":%s,\"title_present\":%s,\"uninstall_called\":%s,\"journal_warning\":%s,\"error_code\":\"0x%08x\",\"message\":",test_cleanup.download,test_cleanup.running?"true":"false",test_cleanup.checked?"true":"false",test_cleanup.present?"true":"false",test_cleanup.uninstall_called?"true":"false",test_cleanup.journal_warning?"true":"false",(unsigned)test_cleanup.error_code);jb_str(out,test_cleanup.message);jb_printf(out,"}}");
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
 pthread_mutex_lock(&lock);release_source();test_cleanup_release();install_backend_close();pthread_mutex_unlock(&lock);
}
