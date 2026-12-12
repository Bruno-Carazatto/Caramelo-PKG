#include "native_cleanup.h"
#include "native_ui.h"
#include "drives.h"
#include "log.h"
#include <stdio.h>
#include <string.h>
static native_cleanup_t ui;
void native_cleanup_init(void){memset(&ui,0,sizeof(ui));}
const native_cleanup_t *native_cleanup_get(void){return &ui;}
void native_cleanup_prepare(int id)
{
 memset(&ui,0,sizeof(ui));ui.view=NCLEAN_RESULT;log_line("native-cleanup: review download=%d",id);
 char error[256]="";
 if(!dl_cleanup_inspect(id,&ui.file,error,sizeof(error))){snprintf(ui.message,sizeof(ui.message),"%s",error);return;}
 if(ui.file.pending){snprintf(ui.message,sizeof(ui.message),"Exclusão pendente. Feche e reabra o Caramelo com o HD para concluir e conferir.");return;}
 if(ui.file.install_busy){snprintf(ui.message,sizeof(ui.message),"Arquivo reservado pelo instalador. Aguarde o resultado e reabra o Caramelo.");return;}
 ui.valid=1;ui.view=NCLEAN_REVIEW;
}
void native_cleanup_input(uint32_t b)
{
 if(b&UI_CIRCLE){ui.view=NCLEAN_NONE;return;}
 if(ui.view==NCLEAN_RESULT){if(b&UI_CROSS)ui.view=NCLEAN_NONE;return;}
 if(ui.view!=NCLEAN_REVIEW)return;
 if(b&UI_LEFT)ui.choice=0;
 if((b&UI_RIGHT)&&ui.valid)ui.choice=1;
 if((b&UI_SQUARE)&&ui.valid){ui.consent=!ui.consent;ui.message[0]=0;log_line("native-cleanup: consent download=%d checked=%d",ui.file.id,ui.consent);}
 if(!(b&UI_CROSS))return;
 if(!ui.choice){ui.view=NCLEAN_NONE;return;}
 if(!ui.valid||!ui.consent){snprintf(ui.message,sizeof(ui.message),"Marque com Quadrado que quer excluir somente o arquivo baixado.");return;}
 /* Recheck the displayed queue identity before even verifying write access. */
 dl_cleanup_info_t now;char error[256]="";
 int same=dl_cleanup_inspect(ui.file.id,&now,error,sizeof(error));
 if(!same || now.id!=ui.file.id || now.device!=ui.file.device || now.inode!=ui.file.inode || now.bytes!=ui.file.bytes || now.index!=ui.file.index || strcmp(now.name,ui.file.name) || strcmp(now.file,ui.file.file) || now.pending || now.install_busy){
  ui.valid=ui.consent=ui.choice=0;snprintf(ui.message,sizeof(ui.message),"Arquivo mudou, ficou reservado ou entrou em limpeza. Volte e confira novamente.");return;
 }
 char drive[16];snprintf(drive,sizeof(drive),"ext%d",ui.file.index);
 int ok=ui.file.index<0 || drives_verify(drive,error,sizeof(error));
 if(ok)ok=dl_cleanup_delete_checked(&ui.file,error,sizeof(error));
 log_line("native-cleanup: confirm download=%d content_released=%d",ui.file.id,ok);
 ui.valid=ui.consent=ui.choice=0;ui.view=NCLEAN_RESULT;ui.content_released=ok;
 snprintf(ui.message,sizeof(ui.message),"%s",ok?(error[0]?error:ui.file.index<0?"Pacote interno excluído. Não é necessário reabrir o Caramelo.":"Conteúdo liberado. Feche e reabra o Caramelo com o HD para remover o nome vazio."):error[0]?error:"Limpeza não confirmada. Consulte a fila antes de tentar novamente.");
}
