#include "file_browser.h"
#include "catalog.h"
#include "diagnostics.h"
#include "apps.h"
#include "list_import.h"
#include "dl.h"
#include "drives.h"
#include "fs.h"
#include "json.h"
#include "native_ui.h"
#include "native_install.h"
#include "native_cleanup.h"
#include "installer.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int app_query_calls,app_fixture_count=8,app_fixture_mixed;
int apps_query_start(char *err,size_t n){(void)err;(void)n;app_query_calls++;return 1;}
void apps_query_snapshot(apps_query_t *out){memset(out,0,sizeof(*out));snprintf(out->state,sizeof(out->state),"%s",app_query_calls?"done":"idle");if(app_query_calls){out->total=out->checked=8;out->recognized=5;out->absent=3;snprintf(out->message,sizeof(out->message),"Registro consultado; abertura não confirmada.");}}
int apps_count(void){return app_fixture_count;}
int apps_get(int i,apps_entry_t *e){
    if(i<0||i>=app_fixture_count||i>=APPS_MAX)return 0;
    memset(e,0,sizeof(*e));snprintf(e->title_id,sizeof(e->title_id),"CRML%05d",i);
    e->source=i%3;e->metadata_ok=i%2;e->error=e->metadata_ok?0:2;e->duplicate=i==1;
    snprintf(e->package.title,sizeof(e->package.title),"Homebrew próprio %d",i);
    if(i==7)memset(e->package.title,'A',sizeof(e->package.title)-1);
    snprintf(e->package.app_version,sizeof(e->package.app_version),"1.00");snprintf(e->package.category,sizeof(e->package.category),"gd");
    snprintf(e->package.content_id,sizeof(e->package.content_id),"IV0000-CRML00001_00-TEST000000000000");
    e->package.size=5375524864ULL;
    if(app_query_calls){e->registration_checked=1;e->registered=i%3!=0;}
    if(app_fixture_mixed && i==6){e->registration_checked=0;e->registration_error=-17;}
    if(app_fixture_mixed && i==7){e->registration_checked=0;e->registered=0;}
    return 1;
}
int apps_snapshot(apps_entry_t *out,int capacity,apps_query_t *summary){
    assert(capacity>=APPS_MAX);apps_query_snapshot(summary);
    for(int i=0;i<app_fixture_count;i++)assert(apps_get(i,&out[i]));
    return app_fixture_count;
}
int apps_root(int i,apps_root_t *out){memset(out,0,sizeof(*out));out->opened=i!=2;return 1;}
static int diagnostic_calls;
int diagnostics_collect(diagnostic_t *d){
    diagnostic_calls++;memset(d,0,sizeof(*d));d->sources=catalog_count();d->queue_available=1;d->total=16;d->done=14;d->failed=2;d->native_available=1;
    snprintf(d->installer_state,sizeof(d->installer_state),"idle");snprintf(d->installer_error,sizeof(d->installer_error),"0x00000000");
    for(int i=0;i<DIAGNOSTIC_VOLUMES;i++){d->volumes[i].present=i!=2;d->volumes[i].free=i==2?-1:5375524864LL;d->volumes[i].total=i==2?-1:998211010560LL;snprintf(d->volumes[i].status,sizeof(d->volumes[i].status),"available");snprintf(d->volumes[i].write_test,sizeof(d->volumes[i].write_test),"not_run");}
    return 1;
}
/* Transport behavior tested separately; render/consent uses a controlled list. */
static int fake_import_state,fake_import_starts,fake_import_confirms;
int list_import_start(const char *url,char *err,size_t n){
    if(!catalog_url_valid(url)){snprintf(err,n,"URL invalida.");return 0;}
    fake_import_starts++;fake_import_state=LIST_FETCHING;return 1;
}
void list_import_cancel(void){fake_import_state=LIST_IDLE;}
void list_import_snapshot(list_import_view_t *out,int first){memset(out,0,sizeof(*out));out->state=fake_import_state;out->busy=fake_import_state==LIST_FETCHING;out->bytes=120;out->added=2;out->duplicates=1;out->total=3;out->first=first;out->visible=2;snprintf(out->names[0],CATALOG_NAME,"Fonte propria A");snprintf(out->names[1],CATALOG_NAME,"Fonte propria B");snprintf(out->links[0],256,"https://example.com/own-a.pkg");snprintf(out->links[1],256,"https://example.com/own-b.pkg");snprintf(out->message,sizeof(out->message),"Mensagem do teste");}
int list_import_confirm(char *err,size_t n){(void)err;(void)n;assert(fake_import_state==LIST_PREVIEW);fake_import_confirms++;fake_import_state=LIST_DONE;return 1;}
static int adds, pauses, resumes;
static const char *state = "running";
static const char *fake_downloads_override;
static int fake_hide_row,fake_extra_row;
static const char *fake_row_name="Pacote de teste do renderizador";
static long long fake_row_size=6619136;
int dl_add(const char *url, const char *dir, const char *name, int conns, int insecure,
           const http_opts_t *opts, char *err, size_t n)
{
    (void)name;
    (void)opts;
    (void)err;
    (void)n;
    assert(!strcmp(url, "https://example.com/renderer-test.pkg"));
    assert(strstr(dir, "native-ui-test"));
    assert(conns == 8 && !insecure);
    adds++;
    return 7;
}
int dl_pause(int id)
{
    assert(id == 7);
    pauses++;
    state = "paused";
    return 1;
}
int dl_resume(int id)
{
    assert(id == 7);
    resumes++;
    state = "running";
    return 1;
}
int dl_retry(int id, int insecure)
{
    (void)id;
    (void)insecure;
    return 0;
}
void dl_state_json(jb_t *b)
{
    if(fake_downloads_override){jb_printf(b,"\"downloads\":%s",fake_downloads_override);return;}
    jb_printf(b, "\"downloads\":[");
    if(adds && !fake_hide_row){
        if(fake_extra_row)jb_printf(b,"{\"id\":8,\"name\":\"Outro arquivo\",\"state\":\"done\",\"size\":1,\"done\":1},");
        jb_printf(b,"{\"id\":7,\"name\":");jb_str(b,fake_row_name);
        jb_printf(b,",\"state\":\"%s\",\"done\":%lld,\"size\":%lld}",state,!strcmp(state,"done")?fake_row_size:2048LL,!strcmp(state,"done")?fake_row_size:4096LL);
    }
    jb_printf(b, "]");
}
/* Native renderer/controller test only: no platform registration occurs here. */
static int install_prepares,install_confirms,install_discards,install_cancels,install_acks;
static const char *title_state="idle";
static int fake_download=7,fake_task=77,fake_locked,fake_reject,fake_cancel_delayed,fake_cancel_pending;
static const char *install_state="idle";
static char fake_token[64]="native-token";
static const char *fake_package="{\"title\":\"Aplicativo de teste do controle\",\"title_id\":\"TEST00001\",\"content_id\":\"IV0000-TEST00001_00-PS4DOWNLOADMGR00\",\"app_version\":\"1.00\",\"category\":\"gd\",\"size\":6619136}";
int installer_try_json(jb_t *b)
{
    if(fake_locked)return 0;
    jb_printf(b,"{\"available\":true,\"busy\":%s,\"state\":",(!strcmp(install_state,"running") || (!strcmp(install_state,"failed")&&fake_cancel_pending))?"true":"false");jb_str(b,install_state);
    jb_printf(b,",\"test_title_cleanup\":{\"state\":\"%s\",\"running\":%s,\"title_checked\":true,\"title_present\":false,\"message\":\"Resultado simulado\"}",title_state,!strcmp(title_state,"running")?"true":"false");
    jb_printf(b,",\"cancel_requested\":%s",fake_cancel_pending?"true":"false");
    int stopped=!strncmp(install_state,"cancelled",9);
    jb_printf(b,",\"cancel_transfer_stopped\":%s,\"title_checked\":%s,\"title_present\":%s",stopped?"true":"false",strcmp(install_state,"cancelled_unverified")?"true":"false",!strcmp(install_state,"cancelled_pending_cleanup")?"true":"false");
    jb_printf(b,",\"download_id\":%d,\"task_id\":%d,\"error\":\"%s\",\"error_code\":\"0x00000000\",\"progress\":{\"bytes_total\":4294967338,\"length_total\":5368709120,\"preparing_percent\":100,\"local_copy_percent\":100},\"package\":%s}",fake_download,fake_task,!strcmp(install_state,"failed")?"Parada recusada":"",fake_package);return 1;
}
static int title_reviews,title_confirms,title_discards;
int installer_test_cleanup_prepare(int id,jb_t *out,char *err,size_t n){(void)err;(void)n;assert(id==7);title_reviews++;title_state="review";jb_printf(out,"{\"confirmation\":\"test-token\",\"package\":{\"title\":\"Caramelo - Teste de cancelamento\",\"title_id\":\"CRML00003\",\"app_version\":\"1.00\",\"size\":539885568}}");return 1;}
int installer_test_cleanup_discard(const char *token){assert(!strcmp(token,"test-token"));title_discards++;return 1;}
int installer_test_cleanup_confirm(int id,const char *token,int consent,char *err,size_t n){(void)err;(void)n;assert(id==7 && !strcmp(token,"test-token") && consent);title_confirms++;title_state="running";return 1;}
int installer_prepare(int id,jb_t *out,char *error,size_t n)
{
    assert(id==7);if(fake_reject){snprintf(error,n,"Pacote bloqueado: nao substituir o proprio Caramelo.");return 0;}
    install_prepares++;fake_download=id;install_state="prepared";snprintf(fake_token,sizeof(fake_token),"native-token-%d",install_prepares);
    jb_printf(out,"{\"confirmation\":");jb_str(out,fake_token);jb_printf(out,",\"package\":%s}",fake_package);return 1;
}
int installer_confirm(int id,const char *token,char *error,size_t n)
{
    if(id!=fake_download || strcmp(fake_token,token) || strcmp(install_state,"prepared")){snprintf(error,n,"Confirmacao mudou.");return 0;}
    install_confirms++;install_state="running";return 1;
}
int installer_discard(const char *token)
{
    if(strcmp(fake_token,token)||strcmp(install_state,"prepared"))return 0;
    install_discards++;install_state="idle";return 1;
}
int installer_cancel_if(int id,int task,char *error,size_t n)
{
    if(id!=fake_download||task!=fake_task||strcmp(install_state,"running")){snprintf(error,n,"A tarefa mudou.");return 0;}
    install_cancels++;if(fake_cancel_delayed)fake_cancel_pending=1;else install_state="cancelled";return 1;
}
int installer_acknowledge(void)
{
    if(strcmp(install_state,"interrupted"))return 0;
    install_acks++;install_state="idle";return 1;
}
static int clean_deletes,clean_verifies,clean_pending,clean_pinned,clean_changed,clean_verify_fail,clean_reject,clean_change_on_verify,clean_internal;
int dl_cleanup_inspect(int id,dl_cleanup_info_t *out,char *err,size_t n)
{
    memset(out,0,sizeof(*out));
    if(clean_reject || id!=7 || strcmp(state,"done")){snprintf(err,n,"Escolha um arquivo externo concluido.");return 0;}
    out->id=7;out->index=clean_internal?-1:0;out->device=219;out->inode=100+(unsigned)clean_changed;out->bytes=clean_pending?0:4096;out->pending=clean_pending;out->install_busy=clean_pinned;
    snprintf(out->name,sizeof(out->name),"Pacote baixado de teste.pkg");snprintf(out->file,sizeof(out->file),"caramelo-queue-test.bin");return 1;
}
int __wrap_drives_verify(const char *id,char *err,size_t n)
{
    assert(!strcmp(id,"ext0"));clean_verifies++;if(clean_change_on_verify)clean_changed++;
    if(clean_verify_fail){snprintf(err,n,"HD indisponivel; nada excluido.");return 0;}return 1;
}
int dl_cleanup_delete_checked(const dl_cleanup_info_t *e,char *err,size_t n)
{
    assert(e->id==7 && !strcmp(e->file,"caramelo-queue-test.bin"));
    if(e->inode!=100+(unsigned)clean_changed || clean_pinned || clean_pending){snprintf(err,n,"Arquivo alterado ou reservado.");return 0;}
    clean_deletes++;clean_pending=!clean_internal;return 1;
}
static uint32_t *memory;
static void draw(const char *name)
{
    native_ui_draw(memory + 1);
    assert(memory[0] == 0x1234abcd && memory[NATIVE_WIDTH * NATIVE_HEIGHT + 1] == 0x1234abcd);
    if(getenv("PS4DM_NATIVE_NO_CAPTURE"))return;
    const char *prefix=getenv("PS4DM_NATIVE_CAPTURE_PREFIX");
    if(prefix && strncmp(name,prefix,strlen(prefix)))return;
    char file[160];
    snprintf(file, sizeof(file), "build/screenshots/native-%s.ppm", name);
    FILE *f = fopen(file, "wb");
    assert(f);
    fprintf(f, "P6\n%d %d\n255\n", NATIVE_WIDTH, NATIVE_HEIGHT);
    for (int i = 0; i < NATIVE_WIDTH * NATIVE_HEIGHT; i++)
    {
        uint32_t px = memory[i + 1];
        unsigned char rgb[] = {px >> 16, px >> 8, px};
        fwrite(rgb, 1, 3, f);
    }
    assert(!fclose(f));
}
/* Named menu is separate from the existing review/consent being exercised. */
static void open_install_review(void){native_ui_input(UI_CROSS);native_ui_input(UI_CROSS);}
static void open_cleanup_review(void){native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);}
/* Exercise the visible keyboard with pad presses, without a test-only setter. */
static void keyboard_type_suffix(const char *suffix)
{
    const char *layout="1234567890-_abcdefghijklmnopqrstuvwxyz.:/?=&%#+@ABCDEFGHIJKLMNOPQRSTUVWXYZ!$'()*,;~[]^`{}|<>\\\"";
    int at=0;
    for(const char *p=suffix;*p;p++){
        const char *target=strchr(layout,*p);assert(target);int next=(int)(target-layout);
        while(at<next){native_ui_input(UI_RIGHT);at++;}
        while(at>next){native_ui_input(UI_LEFT);at--;}
        native_ui_input(UI_CROSS);
    }
}
int main(void)
{
    assert(mkdir("build/screenshots", 0755) == 0 || errno == EEXIST);
    char path[] = "/tmp/native-ui-test.XXXXXX";
    assert(mkdtemp(path));
    const char *roots[] = {path};
    fs_set_roots(roots, 1);
    catalog_init(path);
    drives_init(path);
    memory = calloc(NATIVE_WIDTH * NATIVE_HEIGHT + 2, sizeof(*memory));
    assert(memory);
    memory[0] = memory[NATIVE_WIDTH * NATIVE_HEIGHT + 1] = 0x1234abcd;
    assert(native_ui_init(path, "http://192.0.2.10:8130"));
    draw("inicio-vazio");
    native_ui_input(UI_OPTIONS);
    draw("armazenamento");
    native_ui_input(UI_SQUARE);
    native_ui_input(UI_CIRCLE);
    native_ui_input(UI_DOWN);
    native_ui_input(UI_CROSS);
    draw("teclado");
    native_ui_input(UI_OPTIONS);
    assert(catalog_count() == 0 && adds == 0);
    native_ui_input(UI_CIRCLE);
    char err[192] = "";
    assert(catalog_add("https://example.com/renderer-test.pkg", "Teste do renderizador", err, sizeof(err)));
    assert(native_ui_init(path, "http://192.0.2.10:8130"));
    native_ui_input(UI_DOWN);
    draw("inicio-catalogo");
    native_ui_input(UI_CROSS);
    draw("confirmacao");
    assert(adds == 0);
    native_ui_input(UI_CIRCLE);
    assert(adds == 0);
    native_ui_input(UI_CROSS);
    native_ui_input(UI_CROSS);
    assert(adds == 1 && native_ui_page() == 2);
    draw("downloads");
    native_ui_input(UI_CROSS);
    assert(pauses == 1);
    draw("pausado");
    native_ui_input(UI_CROSS);
    assert(resumes == 1);
    native_ui_input(UI_L1);
    assert(native_ui_page() == 1);
    draw("arquivos");
    native_ui_input(UI_R1);
    native_ui_input(UI_R1);
    assert(native_ui_page() == 3);
    draw("configuracoes");
    /* Completed queue entry -> explicit native installation review. */
    state="done";assert(native_ui_init(path,"http://192.0.2.10:8130"));
    native_ui_input(UI_R1);native_ui_input(UI_R1);native_ui_input(UI_DOWN);draw("b36-concluido");
    /* Opening named actions/Back never prepares, installs, verifies or deletes. */
    native_ui_input(UI_SQUARE);native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_OPTIONS);
    assert(!install_prepares && !install_confirms && !clean_deletes && !clean_verifies);
    draw("b44-acoes-arquivo");native_ui_input(UI_CIRCLE);
    native_ui_input(UI_CROSS);native_ui_input(UI_DOWN);draw("b44-acao-excluir-nomeada");native_ui_input(UI_CIRCLE);
    native_ui_input(UI_CROSS);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
    assert(!install_prepares && !clean_deletes);
    native_ui_input(UI_CROSS);fake_hide_row=1;native_ui_input(UI_CROSS);assert(!install_prepares && !clean_deletes);draw("b44-arquivo-removido-do-menu");native_ui_input(UI_CROSS);fake_hide_row=0;
    native_ui_input(UI_CROSS);fake_row_name="Arquivo renomeado";native_ui_input(UI_CROSS);assert(!install_prepares && !clean_deletes);native_ui_input(UI_CROSS);fake_row_name="Pacote de teste do renderizador";
    native_ui_input(UI_CROSS);fake_row_size++;native_ui_input(UI_CROSS);assert(!install_prepares && !clean_deletes);native_ui_input(UI_CROSS);fake_row_size--;
    {char longfile[512];memset(longfile,'M',511);longfile[511]=0;fake_row_name=longfile;native_ui_input(UI_CROSS);draw("b44-nome-longo-acoes");native_ui_input(UI_CIRCLE);fake_row_name="Pacote de teste do renderizador";}
    native_ui_input(UI_CROSS);state="running";native_ui_input(UI_CROSS);assert(!install_prepares && !clean_deletes);native_ui_input(UI_CROSS);state="done";
    fake_row_name="Caramelo-Teste-PKG-5GiB-CRML00004.pkg";fake_row_size=5375524864LL;draw("b44-fila-5gib");native_ui_input(UI_CROSS);draw("b44-acoes-5gib");native_ui_input(UI_CIRCLE);fake_row_name="Pacote de teste do renderizador";fake_row_size=6619136;
    native_ui_input(UI_L2);assert(native_install_get()->view==NINSTALL_TEST_REVIEW && !native_install_get()->test_choice && !native_install_get()->test_consent);draw("b43-revisao-remocao-teste");
    native_ui_input(UI_OPTIONS);assert(!title_confirms);native_ui_input(UI_CROSS);assert(title_discards==1 && !title_confirms);
    native_ui_input(UI_L2);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(!title_confirms);
    native_ui_input(UI_SQUARE);native_ui_input(UI_CIRCLE);assert(title_discards==2 && !title_confirms);
    native_ui_input(UI_L2);native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(title_confirms==1 && title_reviews==3);draw("b43-remocao-em-andamento");
    title_state="pending";draw("b43-registro-ainda-presente");assert(!native_install_get()->test_running);
    title_state="unverified";draw("b43-consulta-final-indisponivel");
    title_state="done";draw("b43-titulo-ausente");
    native_ui_input(UI_CROSS);assert(title_confirms==1 && !install_confirms && !install_cancels && !clean_deletes);
    native_ui_input(UI_L2);title_state="expired";native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(title_confirms==1 && !native_install_get()->test_valid);if(native_install_get()->view)native_ui_input(UI_CIRCLE);
    open_install_review();assert(native_install_get()->view==NINSTALL_REVIEW);
    assert(install_prepares==1 && install_confirms==0 && !native_install_get()->choice && !native_install_get()->consent);
    draw("b36-conferir-pkg");native_ui_input(UI_CROSS);assert(install_discards==1 && !install_confirms);
    open_install_review();native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
    assert(!install_confirms && native_install_get()->view==NINSTALL_REVIEW);
    native_ui_input(UI_OPTIONS);assert(native_install_get()->view==NINSTALL_REVIEW);
    native_ui_input(UI_SQUARE);assert(native_install_get()->consent);draw("b36-confirmar-instalacao");
    native_ui_input(UI_CROSS);assert(install_confirms==1);draw("b36-progresso-instalacao");
    assert(native_install_get()->bytes==4294967338ULL && native_install_get()->total==5368709120ULL);
    fake_locked=1;draw("b36-progresso-cache");assert(native_install_get()->bytes==4294967338ULL);fake_locked=0;
    native_ui_input(UI_CIRCLE);assert(!native_install_get()->view && !strcmp(install_state,"running"));
    native_ui_input(UI_TRIANGLE);assert(native_install_get()->view==NINSTALL_STATUS && install_prepares==2 && install_confirms==1);
    native_ui_input(UI_SQUARE);assert(native_install_get()->view==NINSTALL_CANCEL);draw("b36-conferir-cancelamento");
    native_ui_input(UI_CROSS);assert(!install_cancels && native_install_get()->view==NINSTALL_STATUS);
    fake_cancel_delayed=1;
    native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(install_cancels==1);draw("b41-cancelamento-solicitado");
    assert(native_install_get()->busy && native_install_get()->cancel_requested && strstr(native_install_get()->message,"solicitado"));
    native_ui_input(UI_SQUARE);assert(native_install_get()->view==NINSTALL_STATUS && install_cancels==1);
    install_state="failed";draw("b41-cancelamento-nao-confirmado");
    assert(native_install_get()->busy && strstr(native_install_get()->message,"não confirmado") && !strstr(native_install_get()->message,"concluído"));
    install_state="cancelled";fake_cancel_pending=0;fake_cancel_delayed=0;draw("b41-cancelamento-concluido");
    assert(!native_install_get()->busy && strstr(native_install_get()->message,"concluído"));
    native_ui_input(UI_CIRCLE);native_ui_input(UI_TRIANGLE);assert(strstr(native_install_get()->message,"concluído"));
    draw("b41-cancelamento-reaberto");
    install_state="cancelled_pending_cleanup";draw("b42-registro-pendente");
    assert(native_install_get()->title_present && strstr(native_install_get()->message,"registrado") && !strstr(native_install_get()->message,"concluído"));
    install_state="cancelled_unverified";draw("b42-consulta-pendente");
    assert(!native_install_get()->title_checked && !strstr(native_install_get()->message,"concluído"));
    install_state="cancelled";draw("b42-cancelamento-conferido");assert(strstr(native_install_get()->message,"concluído"));
    /* A remotely changed task must not be cancelled from an outdated dialog. */
    install_state="running";native_ui_input(UI_SQUARE);assert(!strstr(native_install_get()->message,"concluído"));fake_task=78;
    native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(install_cancels==1);fake_task=77;
    install_state="interrupted";native_ui_input(UI_SQUARE);assert(native_install_get()->view==NINSTALL_ACK);draw("b36-conferir-interrupcao");
    native_ui_input(UI_CROSS);assert(!install_acks);native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(install_acks==1);
    native_ui_input(UI_CIRCLE);
    /* Same download but another frontend replaced the token: refuse and require a new review. */
    open_install_review();snprintf(fake_token,sizeof(fake_token),"other-browser-token");
    native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
    assert(install_confirms==1 && !native_install_get()->review_valid);native_ui_input(UI_CIRCLE);install_state="idle";
    /* Expired/remote-replaced reviews retain the original identity and cannot start. */
    open_install_review();install_state="expired";draw("b36-confirmacao-expirada");native_ui_input(UI_RIGHT);native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);assert(install_confirms==1);
    install_state="idle";open_install_review();fake_download=8;snprintf(fake_token,sizeof(fake_token),"other-browser-token");draw("b36-confirmacao-alterada");
    assert(native_install_get()->review_id==7 && !native_install_get()->review_valid);native_ui_input(UI_CIRCLE);assert(install_confirms==1);
    fake_download=7;install_state="idle";fake_reject=1;open_install_review();draw("b36-pacote-recusado");assert(strstr(native_install_get()->message,"bloqueado"));assert(install_confirms==1);fake_reject=0;
    native_ui_input(UI_CIRCLE);assert(native_ui_init(path,"http://192.0.2.10:8130"));
    native_ui_input(UI_R1);native_ui_input(UI_R1);native_ui_input(UI_R1);
    /* Native cleanup uses a separate, default-Back confirmation and preserves installation. */
    assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_R1);native_ui_input(UI_DOWN);draw("b37-fila");
    open_cleanup_review();assert(native_cleanup_get()->view==NCLEAN_REVIEW && !native_cleanup_get()->choice && !native_cleanup_get()->consent);
    draw("b37-conferir-exclusao");native_ui_input(UI_CROSS);assert(!clean_deletes && !clean_verifies && !native_cleanup_get()->view);
    open_cleanup_review();native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(!clean_deletes && !clean_verifies);
    native_ui_input(UI_OPTIONS);assert(native_cleanup_get()->view==NCLEAN_REVIEW);
    native_ui_input(UI_SQUARE);assert(native_cleanup_get()->consent);draw("b37-confirmar-exclusao");
    native_ui_input(UI_CROSS);assert(clean_deletes==1 && clean_verifies==1 && native_cleanup_get()->content_released);draw("b37-reabrir-para-concluir");
    native_ui_input(UI_CROSS);open_cleanup_review();assert(native_cleanup_get()->view==NCLEAN_RESULT && !native_cleanup_get()->valid);draw("b37-exclusao-pendente");native_ui_input(UI_CIRCLE);
    clean_pending=0;clean_pinned=1;open_cleanup_review();assert(native_cleanup_get()->view==NCLEAN_RESULT && !native_cleanup_get()->valid);draw("b37-arquivo-reservado");native_ui_input(UI_CIRCLE);clean_pinned=0;
    open_cleanup_review();clean_changed++;native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(clean_deletes==1 && clean_verifies==1 && !native_cleanup_get()->valid);native_ui_input(UI_CIRCLE);clean_changed=0;
    /* A change during verification is rejected by the backend recheck, not deleted. */
    open_cleanup_review();clean_change_on_verify=1;native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(clean_deletes==1 && !native_cleanup_get()->content_released);native_ui_input(UI_CIRCLE);clean_change_on_verify=clean_changed=0;
    clean_verify_fail=1;open_cleanup_review();native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(clean_deletes==1 && !native_cleanup_get()->content_released);draw("b37-hd-indisponivel");native_ui_input(UI_CIRCLE);clean_verify_fail=0;
    clean_internal=1;{int verifies=clean_verifies;
    open_cleanup_review();assert(native_cleanup_get()->view==NCLEAN_REVIEW && native_cleanup_get()->file.index==-1);draw("b38-interno-revisao");
    native_ui_input(UI_CROSS);assert(clean_verifies==verifies);
    open_cleanup_review();native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(!native_cleanup_get()->content_released);
    native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);assert(native_cleanup_get()->content_released && clean_verifies==verifies);draw("b38-interno-excluido");native_ui_input(UI_CIRCLE);
    }clean_internal=0;
    clean_reject=1;open_cleanup_review();assert(native_cleanup_get()->view==NCLEAN_RESULT);native_ui_input(UI_CIRCLE);clean_reject=0;
    state="running";{int old=clean_deletes;native_ui_input(UI_SQUARE);assert(!native_cleanup_get()->view && clean_deletes==old);}state="done";
    assert(install_confirms==1 && install_cancels==1);assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_R1);native_ui_input(UI_R1);
    assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_R1);native_ui_input(UI_DOWN);
    native_ui_input(UI_CROSS);fake_extra_row=1;native_ui_input(UI_CROSS);assert(native_install_get()->review_id==7 && native_install_get()->view==NINSTALL_REVIEW);native_ui_input(UI_CIRCLE);fake_extra_row=0;
    // Long untrusted names and URLs must not write past the framebuffer.
    char longname[128];
    memset(longname, 'M', 127);
    longname[127] = 0;
    assert(catalog_add("https://example.com/long.pkg", longname, err, sizeof(err)));
    native_ui_input(UI_R1);
    native_ui_input(UI_DOWN);
    native_ui_input(UI_RIGHT);
    draw("nome-longo");
    /* Library filters managed completed .pkg only; actions use stable task identity. */
    {
        int prepares=install_prepares, confirms=install_confirms, deletes=clean_deletes, verifies=clean_verifies;
        const char *mixed="[{\"id\":8,\"name\":\"Ativo.pkg\",\"state\":\"running\",\"external\":false},{\"id\":9,\"name\":\"dados.bin\",\"state\":\"done\"},{\"id\":10,\"name\":\"Teste-HD.PkG\",\"state\":\"done\",\"external\":true,\"size\":5375524864,\"done\":5375524864},{\"id\":7,\"name\":\"Teste-Interno.pkg\",\"state\":\"done\",\"external\":false,\"size\":6619136,\"done\":6619136}]";
        fake_downloads_override=mixed;state="done";install_state="idle";
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_DOWN);
        draw("b45-biblioteca-todos");
        native_ui_input(UI_RIGHT);draw("b45-biblioteca-interno");
        for(int i=0;i<50;i++)native_ui_input(UI_DOWN);
        native_ui_input(UI_CROSS);draw("b45-biblioteca-acoes");
        assert(install_prepares==prepares && clean_deletes==deletes);native_ui_input(UI_CROSS);
        assert(native_install_get()->review_id==7 && install_prepares==prepares+1);native_ui_input(UI_CIRCLE);
        native_ui_input(UI_CROSS);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        assert(native_cleanup_get()->view==NCLEAN_REVIEW && native_cleanup_get()->file.id==7);native_ui_input(UI_CIRCLE);
        assert(install_confirms==confirms && clean_deletes==deletes && clean_verifies==verifies);
        native_ui_input(UI_RIGHT);draw("b45-biblioteca-hd");native_ui_input(UI_CROSS);draw("b45-biblioteca-hd-acoes");native_ui_input(UI_CIRCLE);
        /* O returns to tabs; left/right on tabs switch pages, not the filter. */
        native_ui_input(UI_CIRCLE);native_ui_input(UI_RIGHT);assert(native_ui_page()==2);
        /* Empty, active and non-PKG rows never dispatch installation or deletion. */
        fake_downloads_override="[{\"id\":7,\"name\":\"Ativo.pkg\",\"state\":\"running\"},{\"id\":9,\"name\":\"dados.bin\",\"state\":\"done\"}]";
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_DOWN);draw("b45-biblioteca-vazia");native_ui_input(UI_CROSS);native_ui_input(UI_SQUARE);
        assert(install_prepares==prepares+1 && clean_deletes==deletes);
        /* Pending cleanup stays visible and cannot open new actions. */
        fake_downloads_override="[{\"id\":7,\"name\":\"Pendente.pkg\",\"state\":\"done\",\"delete_pending\":true}]";
        native_ui_input(UI_CROSS);draw("b45-biblioteca-limpeza-pendente");native_ui_input(UI_CROSS);native_ui_input(UI_SQUARE);
        assert(install_prepares==prepares+1 && clean_deletes==deletes && clean_verifies==verifies);
        /* Library menu rejects a row that disappeared; cannot target replacement. */
        fake_downloads_override=mixed;native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
        fake_downloads_override="[]";native_ui_input(UI_CROSS);draw("b45-biblioteca-alterada");native_ui_input(UI_CIRCLE);
        assert(install_prepares==prepares+1 && clean_deletes==deletes);
        /* More rows than fit, very long names, and >4 GiB render within bounds. */
        jb_t many;jb_init(&many);jb_printf(&many,"[");
        char huge[256];memset(huge,'L',sizeof(huge)-5);memcpy(huge+sizeof(huge)-5,".pkg",5);
        for(int i=0;i<14;i++){if(i)jb_printf(&many,",");jb_printf(&many,"{\"id\":%d,\"name\":",100+i);jb_str(&many,i==13?huge:"Pacote para rolagem.pkg");jb_printf(&many,",\"state\":\"done\",\"external\":true,\"size\":5375524864,\"done\":5375524864}");}jb_printf(&many,"]");
        fake_downloads_override=many.buf;assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_R1);native_ui_input(UI_DOWN);
        for(int i=0;i<20;i++){native_ui_input(UI_DOWN);}
        draw("b45-biblioteca-rolagem-nome-longo");
        for(int i=0;i<20;i++){native_ui_input(UI_UP);}
        draw("b45-biblioteca-foco-menu");
        fake_downloads_override=NULL;jb_free(&many);
        assert(install_confirms==confirms && clean_deletes==deletes && clean_verifies==verifies);
    }
    /* Settings routes are reversible; open/Back never starts a side effect. */
    {
        int old_adds=adds,old_deletes=clean_deletes,old_confirms=install_confirms,old_verifies=clean_verifies;
        int old_prepares=install_prepares,old_titles=title_confirms,old_count=catalog_count();
        assert(native_ui_init(path,"http://192.0.2.10:8130"));
        native_ui_input(UI_L1);assert(native_ui_page()==3);draw("b46-configuracoes-menu");
        native_ui_input(UI_DOWN);draw("b46-configuracoes-armazenamento");
        native_ui_input(UI_CROSS);draw("b46-configuracoes-espaco");native_ui_input(UI_SQUARE);native_ui_input(UI_CIRCLE);
        assert(clean_verifies==old_verifies && adds==old_adds && clean_deletes==old_deletes);
        native_ui_input(UI_DOWN);draw("b46-configuracoes-links");native_ui_input(UI_CROSS);draw("b46-configuracoes-teclado");
        native_ui_input(UI_CIRCLE);assert(native_ui_page()==3 && catalog_count()==old_count);
        /* Invalid HTTPS prefix: remain in keyboard, no catalog or transfer change. */
        native_ui_input(UI_CROSS);native_ui_input(UI_OPTIONS);
        assert(native_ui_page()==3 && catalog_count()==old_count && adds==old_adds);draw("b46-configuracoes-link-invalido");
        keyboard_type_suffix("example.com/settings-test.pkg");native_ui_input(UI_OPTIONS);
        assert(native_ui_page()==0 && catalog_count()==old_count+1 && adds==old_adds);
        catalog_entry_t entry;assert(catalog_get(old_count,&entry));assert(!strcmp(entry.url,"https://example.com/settings-test.pkg"));
        draw("b46-link-salvo-inicio");
        catalog_init(path);assert(catalog_count()==old_count+1 && catalog_get(old_count,&entry));assert(!strcmp(entry.url,"https://example.com/settings-test.pkg"));
        /* No saving on O, including partially typed content. */
        native_ui_input(UI_L1);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);native_ui_input(UI_CIRCLE);
        assert(native_ui_page()==3 && catalog_count()==old_count+1 && adds==old_adds);
        /* Third settings row opens library with All, not destructive shortcuts. */
        native_ui_input(UI_DOWN);
        draw("b46-configuracoes-biblioteca");native_ui_input(UI_CROSS);assert(native_ui_page()==1);draw("b46-configuracoes-biblioteca-aberta");
        native_ui_input(UI_CIRCLE);native_ui_input(UI_L1);assert(native_ui_page()==0);
        native_ui_input(UI_L1);native_ui_input(UI_DOWN);native_ui_input(UI_UP);
        native_ui_input(UI_RIGHT);assert(native_ui_page()==0); /* Up returned focus to tabs. */
        assert(clean_verifies==old_verifies && adds==old_adds && clean_deletes==old_deletes && install_confirms==old_confirms && install_prepares==old_prepares && title_confirms==old_titles);
    }
    /* Saving an existing URL must select it, not the most recently appended link. */
    {
        int old_count=catalog_count(),old_adds=adds;
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_L1);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        keyboard_type_suffix("example.com/renderer-test.pkg");native_ui_input(UI_OPTIONS);
        assert(native_ui_page()==0 && catalog_count()==old_count && adds==old_adds);
        native_ui_input(UI_CROSS);assert(adds==old_adds);draw("b46-link-duplicado-confirmacao");
        native_ui_input(UI_CROSS);assert(adds==old_adds+1); /* Fake dl_add asserts exact original URL. */
    }
    /* Source metadata: independent menu, keyboard and explicit remove consent. */
    {
        int old_adds=adds,old_confirms=install_confirms,old_deletes=clean_deletes,old_verifies=clean_verifies,old_titles=title_confirms;
        catalog_entry_t original,current;assert(catalog_get(0,&original));int count=catalog_count();
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_DOWN);
        native_ui_input(UI_SQUARE);native_ui_input(UI_OPTIONS);native_ui_input(UI_RIGHT);native_ui_input(UI_SQUARE);draw("b47-fonte-acoes");native_ui_input(UI_CIRCLE);
        assert(catalog_count()==count && adds==old_adds);
        native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);draw("b47-editar-nome");
        for(size_t i=0;i<strlen(original.name);i++)native_ui_input(UI_SQUARE);
        keyboard_type_suffix("Caramelo");native_ui_input(UI_TRIANGLE); /* name space */
        native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);assert(catalog_get(0,&current) && !strcmp(current.name,original.name));
        native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);
        for(size_t i=0;i<strlen(original.name);i++)native_ui_input(UI_SQUARE);
        native_ui_input(UI_OPTIONS);assert(catalog_get(0,&current) && !strcmp(current.name,original.name));draw("b47-nome-vazio-recusado");
        keyboard_type_suffix("Novo");native_ui_input(UI_OPTIONS);assert(catalog_get(0,&current) && !strcmp(current.name,"Novo") && !strcmp(current.url,original.url));draw("b47-nome-salvo");
        catalog_init(path);assert(catalog_get(0,&current) && !strcmp(current.name,"Novo"));
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);draw("b47-remover-revisao");
        native_ui_input(UI_CROSS);assert(catalog_count()==count); /* Back default */
        native_ui_input(UI_CROSS);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(catalog_count()==count);draw("b47-remover-sem-consentimento");
        native_ui_input(UI_SQUARE);native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);assert(catalog_count()==count);
        /* Remote rename after capture must make removal fail, even after consent. */
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        assert(catalog_rename_checked(&current,"Mudou fora",err,sizeof(err)));
        native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(catalog_count()==count);draw("b47-fonte-alterada-recusada");native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);
        assert(catalog_get(0,&current) && !strcmp(current.name,"Mudou fora"));
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);draw("b47-remover-consentimento");native_ui_input(UI_CROSS);
        assert(catalog_count()==count-1);catalog_init(path);assert(catalog_count()==count-1);draw("b47-fonte-removida");
        assert(catalog_get(0,&current) && strcmp(current.url,original.url));
        /* Edit review rejects a changed source; cannot overwrite the newer name. */
        native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);assert(catalog_rename_checked(&current,"Mais recente",err,sizeof(err)));native_ui_input(UI_OPTIONS);
        assert(catalog_get(0,&current) && !strcmp(current.name,"Mais recente"));native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);
        /* UTF-8 backspace removes whole last code point, not half a character. */
        assert(catalog_rename_checked(&current,"Café",err,sizeof(err)));
        native_ui_input(UI_SQUARE);native_ui_input(UI_CROSS);native_ui_input(UI_SQUARE);native_ui_input(UI_OPTIONS);
        assert(catalog_get(0,&current) && !strcmp(current.name,"Caf"));
        /* Manage shortcut on fourth settings row clamps and opens source list. */
        native_ui_input(UI_L1);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);
        draw("b47-configuracoes-gerenciar");native_ui_input(UI_CROSS);assert(native_ui_page()==0);
        /* Empty-source state and last removal remain usable; Square cannot remove Add. */
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_DOWN);
        while(catalog_count()){
            native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
            native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
        }
        native_ui_input(UI_SQUARE);native_ui_input(UI_OPTIONS);native_ui_input(UI_CIRCLE);draw("b47-fontes-vazio");
        catalog_init(path);assert(catalog_count()==0);
        assert(adds==old_adds && install_confirms==old_confirms && clean_deletes==old_deletes && clean_verifies==old_verifies && title_confirms==old_titles);
    }
    /* Import consults first, previews, and never confirms via OPTIONS/implicit X. */
    {
        int old_adds=adds,old_deletes=clean_deletes,old_installs=install_confirms,old_count=catalog_count();
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_L1);native_ui_input(UI_DOWN);
        for(int i=0;i<4;i++){native_ui_input(UI_DOWN);}draw("b48-configuracoes-importar");native_ui_input(UI_CROSS);draw("b48-importar-url");
        native_ui_input(UI_OPTIONS);assert(!fake_import_starts);native_ui_input(UI_CIRCLE);assert(native_ui_page()==3);
        native_ui_input(UI_CROSS);keyboard_type_suffix("example.com/list.json");native_ui_input(UI_OPTIONS);assert(fake_import_starts==1);draw("b48-importar-consultando");
        native_ui_input(UI_CROSS);native_ui_input(UI_SQUARE);native_ui_input(UI_OPTIONS);assert(!fake_import_confirms);
        fake_import_state=LIST_PREVIEW;draw("b48-importar-previa");native_ui_input(UI_OPTIONS);assert(!fake_import_confirms);
        native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);assert(!fake_import_confirms);draw("b48-importar-sem-consentimento");
        native_ui_input(UI_CIRCLE);assert(fake_import_state==LIST_IDLE && catalog_count()==old_count);
        native_ui_input(UI_CROSS);keyboard_type_suffix("example.com/list.json");native_ui_input(UI_OPTIONS);fake_import_state=LIST_PREVIEW;
        native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);draw("b48-importar-confirmacao");native_ui_input(UI_CROSS);assert(fake_import_confirms==1);draw("b48-importar-concluido");
        native_ui_input(UI_CROSS);assert(native_ui_page()==0 && fake_import_state==LIST_IDLE);
        assert(adds==old_adds && clean_deletes==old_deletes && install_confirms==old_installs && catalog_count()==old_count);
    }
    /* URL edits require a separate review and must not start a transfer/install. */
    {
        int old_adds=adds,old_deletes=clean_deletes,old_installs=install_confirms;
        assert(catalog_add("https://example.com/old.pkg?token=old","Nome preservado",err,sizeof(err)));
        assert(catalog_add("https://example.com/other.pkg","Outro",err,sizeof(err)));
        int count=catalog_count();catalog_entry_t before,now;assert(catalog_get(0,&before));
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_DOWN);
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);draw("b49-editar-url");
        for(size_t i=0;i<strlen(before.url);i++)native_ui_input(UI_SQUARE);
        native_ui_input(UI_OPTIONS);assert(catalog_get(0,&now) && !strcmp(now.url,before.url));draw("b49-url-invalida");
        keyboard_type_suffix("https://example.com/new.pkg?token=private#part");native_ui_input(UI_OPTIONS);draw("b49-url-revisao");
        native_ui_input(UI_OPTIONS);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
        assert(catalog_get(0,&now) && !strcmp(now.url,before.url));draw("b49-url-sem-confirmacao");
        native_ui_input(UI_SQUARE);native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);
        assert(catalog_get(0,&now) && !strcmp(now.url,before.url));
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        for(size_t i=0;i<strlen(before.url);i++)native_ui_input(UI_SQUARE);
        keyboard_type_suffix("https://example.com/new.pkg?token=private#part");native_ui_input(UI_OPTIONS);
        native_ui_input(UI_CROSS); /* default Back edits again without saving */
        assert(catalog_get(0,&now) && !strcmp(now.url,before.url));native_ui_input(UI_OPTIONS);
        native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);draw("b49-url-confirmar");native_ui_input(UI_CROSS);
        assert(catalog_get(0,&now) && !strcmp(now.url,"https://example.com/new.pkg?token=private#part") && !strcmp(now.name,before.name));draw("b49-url-salva");
        catalog_init(path);assert(catalog_get(0,&now) && !strcmp(now.url,"https://example.com/new.pkg?token=private#part"));
        /* Captured old name cannot overwrite a concurrently changed source. */
        native_ui_input(UI_SQUARE);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);
        native_ui_input(UI_OPTIONS);assert(catalog_rename_checked(&now,"Nome remoto",err,sizeof(err)));
        native_ui_input(UI_SQUARE);native_ui_input(UI_RIGHT);native_ui_input(UI_CROSS);
        assert(catalog_get(0,&now) && !strcmp(now.name,"Nome remoto"));draw("b49-url-fonte-mudou");
        native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);native_ui_input(UI_CIRCLE);
        assert(catalog_count()==count && adds==old_adds && clean_deletes==old_deletes && install_confirms==old_installs);
    }
    /* Diagnostic view is read-only: navigation/refresh cannot trigger queue actions. */
    {
        int old_adds=adds,old_deletes=clean_deletes,old_installs=install_confirms,old_verifies=clean_verifies,count=catalog_count();
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_L1);
        for(int i=0;i<6;i++)native_ui_input(UI_DOWN);
        draw("b50-configuracoes-relatorio");int calls=diagnostic_calls;
        native_ui_input(UI_CROSS);assert(diagnostic_calls==calls+1);draw("b50-relatorio-resumo");
        native_ui_input(UI_SQUARE);native_ui_input(UI_TRIANGLE);native_ui_input(UI_OPTIONS);assert(diagnostic_calls==calls+1);
        native_ui_input(UI_RIGHT);draw("b50-relatorio-armazenamento");native_ui_input(UI_CROSS);assert(diagnostic_calls==calls+2);
        native_ui_input(UI_LEFT);native_ui_input(UI_CIRCLE);assert(native_ui_page()==3);
        assert(catalog_count()==count && adds==old_adds && clean_deletes==old_deletes && install_confirms==old_installs && clean_verifies==old_verifies);
    }
    {
        int old_adds=adds,old_deletes=clean_deletes,old_installs=install_confirms,old_verifies=clean_verifies,count=catalog_count();
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_L1);for(int i=0;i<7;i++)native_ui_input(UI_DOWN);
        draw("b53-configuracoes-catalogo");native_ui_input(UI_CROSS);draw("b53-catalogo-inicial");int query_before=app_query_calls;
        int storage,filter,visible,index,detail;
#define APPS_EXPECT(s,f,n,at,d) do {native_ui_test_apps(&storage,&filter,&visible,&index,&detail);assert(storage==(s) && filter==(f) && visible==(n) && index==(at) && detail==(d));} while(0)
        APPS_EXPECT(0,0,8,0,-1);
        native_ui_input(UI_CROSS);APPS_EXPECT(0,0,8,0,0);draw("b53-detalhes-sem-metadados");
        native_ui_input(UI_SQUARE|UI_TRIANGLE|UI_RIGHT|UI_DOWN|UI_CROSS|UI_OPTIONS);APPS_EXPECT(0,0,8,0,0);assert(app_query_calls==query_before);
        native_ui_input(UI_CIRCLE);APPS_EXPECT(0,0,8,0,-1);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,1,0,-1,-1);draw("b53-filtro-vazio");
        native_ui_input(UI_CROSS);native_ui_input(UI_DOWN);native_ui_input(UI_OPTIONS);APPS_EXPECT(0,1,0,-1,-1);assert(app_query_calls==query_before);
        /* Query still covers the whole captured inventory even with an empty filter. */
        native_ui_input(UI_SQUARE);assert(app_query_calls==query_before+1);APPS_EXPECT(0,1,5,1,-1);draw("b53-reconhecidos");native_ui_input(UI_CROSS);APPS_EXPECT(0,1,5,1,1);draw("b53-detalhes-duplicado");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_RIGHT);APPS_EXPECT(1,1,0,-1,-1);
        native_ui_input(UI_RIGHT);APPS_EXPECT(2,1,3,1,-1);draw("b53-hd1-reconhecidos");
        native_ui_input(UI_DOWN);APPS_EXPECT(2,1,3,4,-1);
        native_ui_input(UI_CROSS);APPS_EXPECT(2,1,3,4,4);draw("b53-detalhes-metadados");
        native_ui_input(UI_CIRCLE);APPS_EXPECT(2,1,3,4,-1);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(2,2,0,-1,-1);
        native_ui_input(UI_LEFT);APPS_EXPECT(1,2,3,0,-1);
        native_ui_input(UI_LEFT);APPS_EXPECT(0,2,3,0,-1);draw("b53-nao-reconhecidos");
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,3,0,-1,-1);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,4,0,-1,-1);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,0,8,0,-1);
        app_fixture_mixed=1;
        for(int i=0;i<3;i++)native_ui_input(UI_TRIANGLE);
        APPS_EXPECT(0,3,1,7,-1);native_ui_input(UI_CROSS);draw("b53-detalhes-nome-longo");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,4,1,6,-1);native_ui_input(UI_CROSS);draw("b53-detalhes-erro-consulta");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_TRIANGLE);APPS_EXPECT(0,0,8,0,-1);
        for(int i=0;i<20;i++)native_ui_input(UI_DOWN);
        APPS_EXPECT(0,0,8,7,-1);draw("b53-catalogo-rolagem");
        native_ui_input(UI_UP);native_ui_input(UI_CROSS);APPS_EXPECT(0,0,8,6,6);native_ui_input(UI_CIRCLE);APPS_EXPECT(0,0,8,6,-1);
        /* Every storage/status combination, including an absent/empty view. */
        for(int s=0;s<4;s++){
            for(int f=0;f<5;f++){
                int expected=0;for(int i=0;i<8;i++){
                    int status=i==6?4:i==7?3:i%3?1:2;
                    if((!s || i%3==s-1) && (!f || status==f))expected++;
                }
                native_ui_test_apps(&storage,&filter,&visible,&index,&detail);assert(storage==s && filter==f && visible==expected);
                native_ui_input(UI_TRIANGLE);
            }
            native_ui_input(UI_RIGHT);
        }
        app_fixture_count=0;APPS_EXPECT(0,0,0,-1,-1);native_ui_input(UI_CROSS);APPS_EXPECT(0,0,0,-1,-1);draw("b53-catalogo-vazio");
        app_fixture_count=APPS_MAX;for(int i=0;i<140;i++)native_ui_input(UI_DOWN);
        APPS_EXPECT(0,0,APPS_MAX,127,-1);draw("b53-catalogo-limite");native_ui_input(UI_CROSS);APPS_EXPECT(0,0,APPS_MAX,127,127);native_ui_input(UI_CIRCLE);
        assert(app_query_calls==query_before+1);
        native_ui_input(UI_CIRCLE);assert(native_ui_page()==3);
        app_fixture_count=8;app_fixture_mixed=0;
#undef APPS_EXPECT
        assert(catalog_count()==count && adds==old_adds && clean_deletes==old_deletes && install_confirms==old_installs && clean_verifies==old_verifies);
    }
    /* Real immutable directory capture, rendered/navigated without write callbacks. */
    {
        int old_adds=adds,old_deletes=clean_deletes,old_installs=install_confirms,old_verifies=clean_verifies,count=catalog_count(),old_queries=app_query_calls,old_pauses=pauses,old_resumes=resumes;
        char temp[]="/tmp/caramelo-native-browser-XXXXXX";assert(mkdtemp(temp));
        char internal[1024],external[1024],missing[1024],child[1024],nested[1024],file[1024],longname[256];
        snprintf(internal,sizeof(internal),"%s/internal",temp);snprintf(external,sizeof(external),"%s/external",temp);snprintf(missing,sizeof(missing),"%s/absent",temp);
        assert(!mkdir(internal,0700) && !mkdir(external,0700));
        snprintf(child,sizeof(child),"%s/internal/A-pasta",temp);assert(!mkdir(child,0700));
        snprintf(nested,sizeof(nested),"%s/internal/A-pasta/Aninhada",temp);assert(!mkdir(nested,0700));
        snprintf(file,sizeof(file),"%s/internal/A-pasta/caramelo-download-runtime-test.bin",temp);FILE *f=fopen(file,"wb");assert(f && fwrite("own",1,3,f)==3 && !fclose(f));
        snprintf(child,sizeof(child),"%s/internal/B-vazia",temp);assert(!mkdir(child,0700));
        snprintf(child,sizeof(child),"%s/internal/C-limite",temp);assert(!mkdir(child,0700));
        for(int i=0;i<9;i++){size_t len=strlen(child);assert(len+3<sizeof(child));strcat(child,"/n");assert(!mkdir(child,0700));}
        snprintf(file,sizeof(file),"%s/internal/arquivo.bin",temp);f=fopen(file,"wb");assert(f && fwrite("keep",1,4,f)==4 && !fclose(f));
        snprintf(file,sizeof(file),"%s/internal/link",temp);assert(!symlink("../external",file));
        memset(longname,'W',255);longname[255]=0;snprintf(file,sizeof(file),"%s/internal/%s",temp,longname);f=fopen(file,"wb");assert(f && !fclose(f));
        snprintf(file,sizeof(file),"%s/external/caramelo-queue-proprio.bin",temp);f=fopen(file,"wb");assert(f && !ftruncate(fileno(f),5LL*1024*1024*1024) && !fclose(f));
        const char *roots[]={internal,external,missing};file_browser_test_capture(roots);
        jb_t queue;jb_init(&queue);jb_printf(&queue,"{\"downloads\":[{\"id\":21,\"stored_path\":");
        snprintf(file,sizeof(file),"%s/internal/arquivo.bin",temp);jb_str(&queue,file);
        jb_printf(&queue,"},{\"id\":23,\"stored_path\":");snprintf(file,sizeof(file),"%s/external/caramelo-queue-proprio.bin",temp);jb_str(&queue,file);jb_printf(&queue,"}]}");
        assert(file_browser_classify_queue(queue.buf));jb_free(&queue);

        fb_root_t captured;assert(file_browser_root(0,&captured));
        int folder_id=-1,nested_id=-1,file_id=-1,empty_id=-1,link_id=-1,long_id=-1;
        for(int i=1;i<captured.count;i++){fb_entry_t row;assert(file_browser_get(0,i,&row));
            if(!strcmp(row.name,"A-pasta"))folder_id=i;
            if(!strcmp(row.name,"Aninhada"))nested_id=i;
            if(!strcmp(row.name,"caramelo-download-runtime-test.bin"))file_id=i;
            if(!strcmp(row.name,"B-vazia"))empty_id=i;
            if(!strcmp(row.name,"link"))link_id=i;
            if(!strcmp(row.name,longname))long_id=i;
        }
        assert(folder_id>0 && nested_id>0 && file_id>0 && empty_id>0 && link_id>0 && long_id>0);
        assert(native_ui_init(path,"http://192.0.2.10:8130"));native_ui_input(UI_L1);for(int i=0;i<20;i++)native_ui_input(UI_DOWN);
        draw("b54-configuracoes-arquivos");native_ui_input(UI_CROSS);draw("b54-arquivos-interno");
        int slot,folder,total,selected_id,detail;
#define FILES_EXPECT(s,p,n,at,d) do {native_ui_test_files(&slot,&folder,&total,&selected_id,&detail);assert(slot==(s) && folder==(p) && total==(n) && selected_id==(at) && detail==(d));} while(0)
        FILES_EXPECT(0,0,6,folder_id,-1);
        native_ui_input(UI_SQUARE|UI_OPTIONS|UI_L2|UI_L1|UI_R1);FILES_EXPECT(0,0,6,folder_id,-1);
        native_ui_input(UI_CROSS);FILES_EXPECT(0,folder_id,2,nested_id,-1);draw("b54-arquivos-subpasta");
        native_ui_input(UI_CROSS);FILES_EXPECT(0,nested_id,0,-1,-1);draw("b54-arquivos-vazio");native_ui_input(UI_CROSS);FILES_EXPECT(0,nested_id,0,-1,-1);
        native_ui_input(UI_CIRCLE);FILES_EXPECT(0,folder_id,2,nested_id,-1);
        native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);FILES_EXPECT(0,folder_id,2,file_id,file_id);draw("b54-detalhes-interno");
        native_ui_input(UI_SQUARE|UI_TRIANGLE|UI_OPTIONS|UI_CROSS|UI_RIGHT);FILES_EXPECT(0,folder_id,2,file_id,file_id);
        native_ui_input(UI_CIRCLE);FILES_EXPECT(0,folder_id,2,file_id,-1);native_ui_input(UI_CIRCLE);FILES_EXPECT(0,0,6,folder_id,-1);
        native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);FILES_EXPECT(0,empty_id,0,-1,-1);native_ui_input(UI_CIRCLE);FILES_EXPECT(0,0,6,empty_id,-1);
        for(int i=0;i<20;i++){native_ui_input(UI_DOWN);}FILES_EXPECT(0,0,6,long_id,-1);
        native_ui_input(UI_CROSS);FILES_EXPECT(0,0,6,long_id,long_id);draw("b54-detalhes-nome-longo");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_UP);FILES_EXPECT(0,0,6,link_id,-1);native_ui_input(UI_CROSS);draw("b54-detalhes-link-nao-seguido");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_RIGHT);FILES_EXPECT(1,0,1,1,-1);draw("b54-arquivos-hd");native_ui_input(UI_CROSS);draw("b54-detalhes-5gib");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_RIGHT);FILES_EXPECT(2,0,0,-1,-1);draw("b54-arquivos-hd-ausente");native_ui_input(UI_CROSS);FILES_EXPECT(2,0,0,-1,-1);
        native_ui_input(UI_RIGHT);FILES_EXPECT(0,0,6,folder_id,-1);native_ui_input(UI_LEFT);FILES_EXPECT(2,0,0,-1,-1);
        native_ui_input(UI_RIGHT);FILES_EXPECT(0,0,6,folder_id,-1);
        native_ui_input(UI_TRIANGLE);FILES_EXPECT(0,0,4,folder_id,-1);draw("b55-grupo-fila");
        native_ui_input(UI_CROSS);FILES_EXPECT(0,folder_id,1,nested_id,-1);native_ui_input(UI_CIRCLE);
        native_ui_input(UI_TRIANGLE);FILES_EXPECT(0,0,3,folder_id,-1);native_ui_input(UI_CROSS);FILES_EXPECT(0,folder_id,2,nested_id,-1);native_ui_input(UI_DOWN);native_ui_input(UI_CROSS);draw("b55-detalhes-auxiliar");native_ui_input(UI_CIRCLE);FILES_EXPECT(0,folder_id,2,file_id,-1);native_ui_input(UI_CIRCLE);draw("b55-grupo-auxiliares");
        native_ui_input(UI_TRIANGLE);FILES_EXPECT(0,0,5,folder_id,-1);draw("b55-grupo-outros");
        native_ui_input(UI_TRIANGLE);FILES_EXPECT(0,0,3,folder_id,-1);native_ui_input(UI_TRIANGLE);FILES_EXPECT(0,0,6,folder_id,-1);
        native_ui_input(UI_TRIANGLE);native_ui_input(UI_RIGHT);FILES_EXPECT(1,0,1,1,-1);native_ui_input(UI_CROSS);draw("b55-detalhes-fila");native_ui_input(UI_CIRCLE);
        native_ui_input(UI_TRIANGLE);FILES_EXPECT(1,0,0,-1,-1);draw("b55-filtro-vazio");native_ui_input(UI_CROSS);FILES_EXPECT(1,0,0,-1,-1);
        native_ui_input(UI_CIRCLE);assert(native_ui_page()==3);
        assert(catalog_count()==count && adds==old_adds && clean_deletes==old_deletes && install_confirms==old_installs && clean_verifies==old_verifies && app_query_calls==old_queries && pauses==old_pauses && resumes==old_resumes);
        snprintf(file,sizeof(file),"%s/internal/arquivo.bin",temp);f=fopen(file,"rb");char check[5]={0};assert(f && fread(check,1,4,f)==4 && !fclose(f) && !strcmp(check,"keep"));
        fs_remove_tree(temp);
#undef FILES_EXPECT
    }
    free(memory);
    char file[1024];
    snprintf(file, sizeof(file), "%s/catalog.json", path);
    unlink(file);
    rmdir(path);
    puts("test_native_ui: real CPU rendering, frame bounds, keyboard validation, confirmation, strict TLS, "
         "queue actions, menu and native installation consent/progress/cancellation identity/expiry and native cleanup consent/identity/pending states passed (OS backend mocked)");
    return 0;
}
