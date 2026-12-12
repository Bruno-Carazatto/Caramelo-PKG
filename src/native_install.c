#include "native_install.h"
#include "native_ui.h"
#include "installer.h"
#include "log.h"
#include <stdio.h>
#include <string.h>
static native_install_t ui;
static void package(const char *json,pkg_info_t *p)
{
 memset(p,0,sizeof(*p));if(!json || *json!='{')return;
 json_str(json,"title",p->title,sizeof(p->title));json_str(json,"title_id",p->title_id,sizeof(p->title_id));json_str(json,"content_id",p->content_id,sizeof(p->content_id));
 json_str(json,"app_version",p->app_version,sizeof(p->app_version));json_str(json,"category",p->category,sizeof(p->category));
 long long bytes=json_num(json,"size",0);p->size=bytes>0?(uint64_t)bytes:0;
 p->is_self=json_bool(json,"is_self",0);p->is_patch=json_bool(json,"is_patch",0);
}
void native_install_init(void)
{
 if(ui.confirmation[0])installer_discard(ui.confirmation);
 memset(&ui,0,sizeof(ui));ui.task_id=-1;snprintf(ui.state,sizeof(ui.state),"idle");
}
void native_install_refresh(void)
{
 jb_t b;jb_init(&b);
 if(!installer_try_json(&b) || b.failed){jb_free(&b);return;}
 ui.has_snapshot=1;ui.available=json_bool(b.buf,"available",0);ui.busy=json_bool(b.buf,"busy",0);
 ui.download_id=(int)json_num(b.buf,"download_id",0);ui.task_id=(int)json_num(b.buf,"task_id",-1);ui.system_exists=json_bool(b.buf,"system_exists",0);
 json_str(b.buf,"state",ui.state,sizeof(ui.state));json_str(b.buf,"error",ui.error,sizeof(ui.error));json_str(b.buf,"error_code",ui.error_code,sizeof(ui.error_code));
 const char *p=json_get(b.buf,"progress");long long bytes=json_num(p,"bytes_total",0),total=json_num(p,"length_total",0);
 if(!total){bytes=json_num(p,"bytes",0);total=json_num(p,"total",0);}
 ui.bytes=bytes>0?(uint64_t)bytes:0;ui.total=total>0?(uint64_t)total:0;
 ui.preparing=(int)json_num(p,"preparing_percent",0);ui.local_copy=(int)json_num(p,"local_copy_percent",0);package(json_get(b.buf,"package"),&ui.current);
 if(ui.view==NINSTALL_REVIEW && (strcmp(ui.state,"prepared") || ui.download_id!=ui.review_id)){
  ui.review_valid=0;ui.consent=0;ui.choice=0;snprintf(ui.message,sizeof(ui.message),"A confirmação mudou ou expirou. Volte e selecione o pacote novamente.");
 }
 jb_free(&b);
}
const native_install_t *native_install_get(void){return &ui;}
void native_install_prepare(int id)
{
 log_line("native-install: prepare download=%d",id);
 ui.message[0]=0;ui.consent=ui.choice=0;ui.review_valid=0;
 if(ui.confirmation[0])installer_discard(ui.confirmation);
 ui.confirmation[0]=0;memset(&ui.review,0,sizeof(ui.review));
 jb_t b;jb_init(&b);char error[192]="";
 if(!installer_prepare(id,&b,error,sizeof(error)) || b.failed){
  snprintf(ui.message,sizeof(ui.message),"%s",error[0]?error:"Não foi possível analisar o pacote.");ui.view=NINSTALL_STATUS;
 }else if(json_str(b.buf,"confirmation",ui.confirmation,sizeof(ui.confirmation))){
  package(json_get(b.buf,"package"),&ui.review);ui.review_id=id;ui.review_valid=1;ui.view=NINSTALL_REVIEW;
 }else {ui.view=NINSTALL_STATUS;snprintf(ui.message,sizeof(ui.message),"Confirmação indisponivel. Tente novamente.");}
 jb_free(&b);native_install_refresh();
}
void native_install_status(void){log_line("native-install: open status");ui.message[0]=0;ui.view=NINSTALL_STATUS;ui.choice=0;native_install_refresh();}
static void dismiss_review(void)
{
 if(ui.confirmation[0]){int ok=installer_discard(ui.confirmation);log_line("native-install: discard download=%d matched=%d",ui.review_id,ok);}
 ui.confirmation[0]=0;ui.consent=ui.choice=ui.review_valid=0;ui.view=NINSTALL_NONE;
}
void native_install_input(uint32_t b)
{
 native_install_refresh();
 if(ui.view==NINSTALL_REVIEW){
  if(b&UI_CIRCLE){dismiss_review();return;}
  if(b&UI_LEFT)ui.choice=0;
  if((b&UI_RIGHT)&&ui.review_valid)ui.choice=1;
  if((b&UI_SQUARE)&&ui.review_valid){ui.consent=!ui.consent;ui.message[0]=0;log_line("native-install: consent download=%d checked=%d",ui.review_id,ui.consent);}
  if(b&UI_CROSS){
   if(!ui.choice){dismiss_review();return;}
   if(!ui.review_valid || !ui.consent){snprintf(ui.message,sizeof(ui.message),"Marque com Quadrado que conferiu o pacote antes de confirmar.");return;}
   char error[192]="";
   int ok=installer_confirm(ui.review_id,ui.confirmation,error,sizeof(error));log_line("native-install: confirm download=%d title=%s accepted=%d",ui.review_id,ui.review.title_id,ok);
   if(ok){
    ui.confirmation[0]=0;ui.message[0]=0;ui.view=NINSTALL_STATUS;ui.busy=1;snprintf(ui.state,sizeof(ui.state),"starting");
   }else {snprintf(ui.message,sizeof(ui.message),"%s",error);ui.consent=ui.choice=ui.review_valid=0;}
  }
 }else if(ui.view==NINSTALL_CANCEL || ui.view==NINSTALL_ACK){
  if(b&UI_CIRCLE){ui.view=NINSTALL_STATUS;return;}
  if(b&UI_LEFT)ui.choice=0;
  if(b&UI_RIGHT)ui.choice=1;
  if(b&UI_CROSS){
   if(!ui.choice){ui.view=NINSTALL_STATUS;return;}
   char error[192]="";int ok=ui.view==NINSTALL_CANCEL?installer_cancel_if(ui.cancel_id,ui.cancel_task,error,sizeof(error)):installer_acknowledge();
   log_line("native-install: %s accepted=%d",ui.view==NINSTALL_CANCEL?"cancel confirmed":"manual review confirmed",ok);
   snprintf(ui.message,sizeof(ui.message),"%s",ok?"Pedido registrado. Confira o estado abaixo.":error[0]?error:"O estado mudou; consulte novamente antes de confirmar.");ui.view=NINSTALL_STATUS;ui.choice=0;
  }
 }else if(ui.view==NINSTALL_STATUS){
  if(b&(UI_CIRCLE|UI_CROSS)){ui.view=NINSTALL_NONE;return;}
  if((b&UI_SQUARE)&&ui.busy){ui.cancel_id=ui.download_id;ui.cancel_task=ui.task_id;ui.choice=0;ui.view=NINSTALL_CANCEL;}
  else if((b&UI_SQUARE)&&!strcmp(ui.state,"interrupted")){ui.choice=0;ui.view=NINSTALL_ACK;}
 }
}
