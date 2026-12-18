#include "file_browser.h"
#include "native_ui.h"
#include "native_install.h"
#include "native_cleanup.h"
#include "catalog.h"
#include "diagnostics.h"
#include "apps.h"
#include "list_import.h"
#include "dl.h"
#include "drives.h"
#include "fs.h"
#include "json.h"
#include "log.h"
#include "native_assets.h"
#include "version.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WHITE 0xffffffu
#define MUTED 0xa9adb8u
#define BLUE 0x0070e0u
#define FOCUS 0x57b5ffu
#define PANEL 0x101116u
static uint32_t *fb;
static int page, content, selected, modal, key, selected_dl;
static char download_root[FS_PATH_MAX];
static char notice[256];
static int dl_snapshot(jb_t *b);
static int destination_selected;
static int pkg_filter; /* 0 all, 1 internal, 2 extended; files remain queue-owned. */
/* A menu captures identity, not a row index. Backends still own all file guards. */
typedef struct {
    int id, external, delete_pending;
    long long bytes, total;
    char name[256], path[FS_PATH_MAX + 300];
} download_file_t;
static struct {download_file_t file;int choice,valid;} download_actions;
static void download_file(const char *item, download_file_t *f)
{
    memset(f,0,sizeof(*f));f->id=(int)json_num(item,"id",0);
    f->external=json_bool(item,"external",0);f->delete_pending=json_bool(item,"delete_pending",0);
    f->bytes=json_num(item,"done",-1);f->total=json_num(item,"size",-1);
    json_str(item,"name",f->name,sizeof(f->name));json_str(item,"stored_path",f->path,sizeof(f->path));
}
static void open_download_actions(const char *item)
{
    download_file(item,&download_actions.file);download_actions.choice=0;download_actions.valid=1;
    modal=6;notice[0]=0;log_line("native-file-actions: open download=%d",download_actions.file.id);
}
static int download_action_still_matches(void)
{
    jb_t b;int ok=0;jb_init(&b);
    if(dl_snapshot(&b)){
        const char *p=json_get(b.buf,"downloads"),*item;
        while((p=json_next(p,&item))!=NULL){
            if(json_num(item,"id",0)!=download_actions.file.id)continue;
            download_file_t now;download_file(item,&now);char status[24]="";json_str(item,"state",status,sizeof(status));
            const download_file_t *old=&download_actions.file;
            ok=!strcmp(status,"done") && now.id==old->id && now.external==old->external && now.delete_pending==old->delete_pending &&
                now.bytes==old->bytes && now.total==old->total && !strcmp(now.name,old->name) && !strcmp(now.path,old->path);
            break;
        }
    }
    jb_free(&b);return ok;
}
static void download_actions_input(uint32_t b)
{
    if(b&UI_CIRCLE){log_line("native-file-actions: back download=%d",download_actions.file.id);modal=0;return;}
    if((b&UI_UP) && download_actions.choice>0)download_actions.choice--;
    if((b&UI_DOWN) && download_actions.choice<2)download_actions.choice++;
    if(!(b&UI_CROSS))return;
    if(download_actions.choice==2 || !download_actions.valid){log_line("native-file-actions: back download=%d",download_actions.file.id);modal=0;return;}
    if(!download_action_still_matches()){
        log_line("native-file-actions: refused changed download=%d",download_actions.file.id);download_actions.valid=0;download_actions.choice=2;
        snprintf(notice,sizeof(notice),"O arquivo mudou ou saiu da fila. Volte e selecione novamente.");return;
    }
    notice[0]=0;
    log_line("native-file-actions: review operation=%s download=%d",download_actions.choice==0?"install":"delete-file",download_actions.file.id);
    if(download_actions.choice==0){native_install_prepare(download_actions.file.id);modal=4;}
    else {native_cleanup_prepare(download_actions.file.id);modal=5;}
}
static char root[FS_PATH_MAX], address[128], input[HTTP_URL_MAX];
static char dl_state[24];
static catalog_entry_t chosen;
static catalog_entry_t source_entry;
static int source_choice,source_remove_choice,source_consent;
static int source_url_first;
static char source_pending[HTTP_URL_MAX];
static int import_choice,import_consent,import_first;
static diagnostic_t diagnostic_snapshot;
static int diagnostic_page;
/* Main-thread view state only; no persistence or file operations. */
static int apps_first,apps_selected,apps_storage,apps_status,apps_details=-1;
static apps_entry_t apps_rows[APPS_MAX];
static int apps_map[APPS_MAX],apps_total,apps_visible;
static apps_query_t apps_summary;
static const char *apps_storage_names[]={"Todos","Interno","HD estendido 1","HD estendido 2"};
static const char *apps_status_names[]={"Todos","Reconhecido","Não reconhecido","Não consultado","Falha na consulta"};
static int apps_registration(const apps_entry_t *e)
{
    return e->registration_checked?(e->registered?1:2):e->registration_error?4:3;
}
static void apps_refresh(void)
{
    int previous=apps_visible && apps_selected<apps_visible?apps_map[apps_selected]:-1;
    apps_total=apps_snapshot(apps_rows,APPS_MAX,&apps_summary);
    if(apps_total<0)apps_total=0;
    apps_visible=0;
    for(int i=0;i<apps_total;i++)if((!apps_storage || apps_rows[i].source==apps_storage-1) &&
       (!apps_status || apps_registration(&apps_rows[i])==apps_status))apps_map[apps_visible++]=i;
    if(previous>=0)for(int i=0;i<apps_visible;i++)if(apps_map[i]==previous){apps_selected=i;break;}
    if(apps_selected>=apps_visible)apps_selected=apps_visible?apps_visible-1:0;
    if(apps_selected<apps_first)apps_first=apps_selected;
    if(apps_selected>=apps_first+5)apps_first=apps_selected-4;
}
#ifdef PS4DM_TEST_NATIVE_UI
void native_ui_test_apps(int *storage,int *status,int *count,int *selected_index,int *detail)
{
    apps_refresh();*storage=apps_storage;*status=apps_status;*count=apps_visible;
    *selected_index=apps_visible?apps_map[apps_selected]:-1;*detail=apps_details;
}
#endif
static int files_slot,files_folder,files_selected,files_first,files_detail=-1,files_count,files_total,files_filter;
static int files_ids[FB_NODES],files_all_ids[FB_NODES];
static const char *files_groups[]={"Todos","Da fila","Auxiliares por nome","Outros sem vínculo","Vínculo ambíguo"};
static const char *files_names[]={"Downloads internos","Downloads do HD estendido 1","Downloads do HD estendido 2"};
static const char *files_types[]={"Indisponível","Pasta","Arquivo","Link (não seguido)","Outro (não aberto)"};
static void files_refresh(void)
{
    int previous=files_count && files_selected<files_count?files_ids[files_selected]:-1;
    fb_root_t state;file_browser_root(files_slot,&state);files_count=files_total=0;
    if(state.available){int count=file_browser_list(files_slot,files_folder,files_all_ids,FB_NODES);
        if(count>0)files_total=count;
        for(int i=0;i<files_total;i++){fb_entry_t e;file_browser_get(files_slot,files_all_ids[i],&e);
            if(!files_filter || e.type==FB_DIRECTORY || e.group==files_filter)files_ids[files_count++]=files_all_ids[i];
        }
    }
    if(previous>=0)for(int i=0;i<files_count;i++)if(files_ids[i]==previous){files_selected=i;break;}
    if(files_selected>=files_count)files_selected=files_count?files_count-1:0;
    if(files_selected<files_first)files_first=files_selected;
    if(files_selected>=files_first+5)files_first=files_selected-4;
}
#ifdef PS4DM_TEST_NATIVE_UI
void native_ui_test_files(int *slot,int *folder,int *count,int *selected_id,int *detail)
{
    files_refresh();*slot=files_slot;*folder=files_folder;*count=files_count;
    *selected_id=files_count?files_ids[files_selected]:-1;*detail=files_detail;
}
#endif
static void source_focus(void)
{
    page=0;content=1;selected=0;
    for(int i=0;i<catalog_count();i++)if(catalog_get(i,&chosen) && !strcmp(chosen.url,source_entry.url)){selected=i;break;}
}
static void source_menu_open(const catalog_entry_t *entry)
{
    source_entry=*entry;source_choice=0;source_remove_choice=source_consent=0;modal=7;notice[0]=0;
    log_line("native-catalog: source menu opened");
}
static void source_input(uint32_t b)
{
    if(modal==7){
        if(b & UI_CIRCLE){modal=0;notice[0]=0;log_line("native-catalog: source menu closed");return;}
        if((b&UI_UP) && source_choice)source_choice--;
        if((b&UI_DOWN) && source_choice<3)source_choice++;
        if(b&UI_CROSS){
            notice[0]=0;
            if(source_choice==0){modal=8;key=0;snprintf(input,sizeof(input),"%s",source_entry.name);log_line("native-catalog: name review opened");}
            else if(source_choice==1){modal=12;key=0;snprintf(input,sizeof(input),"%s",source_entry.url);log_line("native-catalog: URL keyboard opened");}
            else if(source_choice==2){modal=9;source_remove_choice=source_consent=0;log_line("native-catalog: remove review opened");}
            else{modal=0;log_line("native-catalog: source menu closed");}
        }
    }else if(modal==13){
        if(b&UI_CIRCLE){modal=12;notice[0]=0;source_consent=source_remove_choice=0;return;}
        if((b&UI_UP) && source_url_first)source_url_first--;
        size_t visible=strcspn(source_pending,"?#");
        if((b&UI_DOWN) && (size_t)(source_url_first+1)*90<visible)source_url_first++;
        if(b&UI_SQUARE)source_consent=!source_consent;
        if(b&UI_LEFT)source_remove_choice=0;
        if(b&UI_RIGHT)source_remove_choice=1;
        if(b&UI_CROSS){
            if(!source_remove_choice){modal=12;notice[0]=0;source_consent=0;return;}
            if(!source_consent){snprintf(notice,sizeof(notice),"Marque a confirmação com Quadrado antes de salvar.");return;}
            char error[192]="";
            if(catalog_relink_checked(&source_entry,source_pending,error,sizeof(error))){
                snprintf(source_entry.url,sizeof(source_entry.url),"%s",source_pending);
                modal=0;source_focus();snprintf(notice,sizeof(notice),"URL salva. Nome, downloads e aplicativos preservados.");
                log_line("native-catalog: source URL saved");
            }else{
                snprintf(notice,sizeof(notice),"%s",error);source_consent=source_remove_choice=0;
                log_line("native-catalog: source URL refused");
            }
        }
    }else if(modal==9){
        if(b&UI_CIRCLE){modal=7;notice[0]=0;return;}
        if(b&UI_SQUARE)source_consent=!source_consent;
        if(b&UI_LEFT)source_remove_choice=0;
        if(b&UI_RIGHT)source_remove_choice=1;
        if(b&UI_CROSS){
            if(!source_remove_choice){modal=7;notice[0]=0;return;}
            if(!source_consent){snprintf(notice,sizeof(notice),"Marque a confirmação com Quadrado antes de remover.");return;}
            char error[192]="";
            if(catalog_remove_checked(&source_entry,error,sizeof(error))){
                modal=0;page=0;content=1;int count=catalog_count();if(selected>count)selected=count;
                snprintf(notice,sizeof(notice),"Fonte removida do catálogo. Arquivos e aplicativos preservados.");
                log_line("native-catalog: source removed count=%d",count);
            }else{snprintf(notice,sizeof(notice),"%s",error);source_consent=0;source_remove_choice=0;log_line("native-catalog: source removal refused");}
        }
    }
}
static const unsigned char *data;
static const char keys[] =
    "1234567890-_abcdefghijklmnopqrstuvwxyz.:/?=&%#+@ABCDEFGHIJKLMNOPQRSTUVWXYZ!$'()*,;~[]^`{}|<>\\\"";
static drive_info_t drive_list[DRIVES_COUNT];
static int drive_selected = 1;
static void refresh_drives(void)
{
    for (int i = 0; i < DRIVES_COUNT; i++)
        drives_get(i, &drive_list[i]);
}
static const char *tabs[] = {"Início", "PKGs Baixados", "Downloads", "Configurações"};

static uint32_t blend(uint32_t dst, uint32_t color, unsigned a)
{
    unsigned r = (((color >> 16) & 255) * a + ((dst >> 16) & 255) * (255 - a)) / 255;
    unsigned g = (((color >> 8) & 255) * a + ((dst >> 8) & 255) * (255 - a)) / 255;
    unsigned b = ((color & 255) * a + (dst & 255) * (255 - a)) / 255;
    return 0xff000000u | (r << 16) | (g << 8) | b;
}
static void rect(int x, int y, int w, int h, uint32_t color)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > NATIVE_WIDTH ? NATIVE_WIDTH : x + w,
        y1 = y + h > NATIVE_HEIGHT ? NATIVE_HEIGHT : y + h;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            fb[j * NATIVE_WIDTH + i] = 0xff000000u | color;
}
static void border(int x, int y, int w, int h, uint32_t c)
{
    rect(x, y, w, 3, c);
    rect(x, y + h - 3, w, 3, c);
    rect(x, y, 3, h, c);
    rect(x + w - 3, y, 3, h, c);
}
static unsigned cp_next(const unsigned char **p)
{
    unsigned c = *(*p)++;
    if ((c == 0xc2 || c == 0xc3) && **p >= 0x80 && **p < 0xc0)
    {
        c = ((c & 31) << 6) | (*(*p)++ & 63);
    }
    else if (c >= 128)
        c = '?';
    if (c < 32 || c > 255)
        c = '?';
    return c;
}
static int text(int x, int y, int size, uint32_t color, const char *s, int maxwidth)
{
    int origin = x;
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    while (*p)
    {
        unsigned cp = cp_next(&p), index = cp - 32;
        unsigned advance = data[4 + index * 2] | ((unsigned)data[5 + index * 2] << 8);
        int step = (int)advance * size / 40;
        if (step < 1)
            step = 1;
        if (x + step > origin + maxwidth)
            break;
        int w = 56 * size / 40, h = 64 * size / 40;
        const unsigned char *atlas = data + 452;
        for (int dy = 0; dy < h && y + dy < NATIVE_HEIGHT; dy++)
            for (int dx = 0; dx < w && x + dx < NATIVE_WIDTH; dx++)
            {
                int sy = dy * 40 / size, sx = dx * 40 / size;
                unsigned a = atlas[((int)index / 16 * 64 + sy) * 896 + (int)index % 16 * 56 + sx];
                int px = x + dx - 4 * size / 40;
                if (a && px >= 0 && px < NATIVE_WIDTH && y + dy >= 0)
                {
                    int pos = (y + dy) * NATIVE_WIDTH + px;
                    fb[pos] = blend(fb[pos], color, a);
                }
            }
        x += step;
    }
    return x - origin;
}
static void logo(int x, int y, int size)
{
    const unsigned char *rgba = data + 452 + 896 * 896;
    for (int dy = 0; dy < size; dy++)
        for (int dx = 0; dx < size; dx++)
        {
            int px = x + dx, py = y + dy;
            if (px < 0 || py < 0 || px >= NATIVE_WIDTH || py >= NATIVE_HEIGHT)
                continue;
            const unsigned char *p = rgba + 4 * ((dy * 512 / size) * 512 + dx * 512 / size);
            if (p[3])
            {
                int pos = py * NATIVE_WIDTH + px;
                fb[pos] = blend(fb[pos], ((unsigned)p[0] << 16) | ((unsigned)p[1] << 8) | p[2], p[3]);
            }
        }
}
static void button(int x, int y, int w, const char *label, int active)
{
    rect(x, y, w, 62, active ? BLUE : PANEL);
    if (active)
        border(x - 5, y - 5, w + 10, 72, FOCUS);
    text(x + 20, y + 10, 27, WHITE, label, w - 35);
}
static void size_text(char *out, size_t n, long long amount)
{
    if (amount < 0)
    {
        snprintf(out, n, "Indisponível");
        return;
    }
    double value = (double)amount;
    int i = 0;
    const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    while (value >= 1024 && i < 4)
    {
        value /= 1024;
        i++;
    }
    snprintf(out, n, "%.1f %s", value, units[i]);
}
static int dl_snapshot(jb_t *b)
{
    jb_init(b);
    jb_printf(b, "{");
    dl_state_json(b);
    jb_printf(b, "}");
    return !b->failed;
}
static int library_matches(const char *item)
{
    char name[256]="",state[24]="";
    if(!json_str(item,"name",name,sizeof(name)) || !json_str(item,"state",state,sizeof(state)) || strcmp(state,"done"))return 0;
    size_t n=strlen(name);
    if(n<4 || name[n-4]!='.' || (name[n-3]!='p' && name[n-3]!='P') ||
       (name[n-2]!='k' && name[n-2]!='K') || (name[n-1]!='g' && name[n-1]!='G'))return 0;
    int external=json_bool(item,"external",0);
    return !pkg_filter || (pkg_filter==1 && !external) || (pkg_filter==2 && external);
}
static int library_count(const char *snapshot)
{
    const char *p=json_get(snapshot,"downloads"),*item;int count=0;
    while((p=json_next(p,&item))!=NULL)if(library_matches(item))count++;
    return count;
}
static const char *library_item(const char *snapshot,int index)
{
    const char *p=json_get(snapshot,"downloads"),*item;int at=0;
    while((p=json_next(p,&item))!=NULL)if(library_matches(item) && at++==index)return item;
    return NULL;
}
static const char *state_label(const char *s)
{
    if (!strcmp(s, "running"))
        return "Baixando";
    if (!strcmp(s, "done"))
        return "Download concluído";
    if (!strcmp(s, "paused"))
        return "Download pausado";
    if (!strcmp(s, "failed"))
        return "Falha no download";
    return "Na fila";
}
int native_ui_init(const char *path, const char *url)
{
    if (NATIVE_ASSETS_LEN != 1851844u || memcmp(NATIVE_ASSETS, "CUI1", 4))
        return 0;
    data = (const unsigned char *)NATIVE_ASSETS;
    page = content = selected = modal = key = 0;
    snprintf(root, sizeof(root), "%s", path);
    snprintf(download_root,sizeof(download_root),"%s",path);destination_selected=0;
    pkg_filter = 0;
    apps_first=apps_selected=apps_storage=apps_status=apps_visible=0;apps_details=-1;
    files_slot=files_folder=files_selected=files_first=files_count=files_filter=0;files_detail=-1;
    snprintf(address, sizeof(address), "%s", url);
    notice[0] = 0;
    memset(&download_actions,0,sizeof(download_actions));
    memset(&source_entry,0,sizeof(source_entry));source_choice=source_remove_choice=source_consent=0;
    list_import_cancel();import_choice=import_consent=import_first=0;
    native_install_init();
    native_cleanup_init();
    return 1;
}
int native_ui_page(void)
{
    return page;
}
void native_ui_input(uint32_t b)
{
    if(modal==18){if(b&UI_CIRCLE){modal=17;files_detail=-1;notice[0]=0;}return;}
    if(modal==17){
        files_refresh();
        if(b&UI_CIRCLE){
            if(!files_folder){modal=0;notice[0]=0;return;}
            fb_entry_t folder;int child=files_folder;
            if(file_browser_get(files_slot,files_folder,&folder))files_folder=folder.parent;else files_folder=0;
            files_selected=files_first=0;files_refresh();
            for(int i=0;i<files_count;i++)if(files_ids[i]==child){files_selected=i;break;}
            return;
        }
        if(b&(UI_LEFT|UI_RIGHT)){
            files_slot=(files_slot+((b&UI_LEFT)?2:1))%FB_ROOTS;
            files_folder=files_selected=files_first=files_count=0;files_detail=-1;notice[0]=0;return;
        }
        if(b&UI_TRIANGLE){files_filter=(files_filter+1)%5;files_selected=files_first=files_count=0;notice[0]=0;return;}
        if((b&UI_UP) && files_selected)files_selected--;
        if((b&UI_DOWN) && files_selected+1<files_count)files_selected++;
        if((b&UI_CROSS) && files_count){
            int id=files_ids[files_selected];fb_entry_t row;
            if(file_browser_get(files_slot,id,&row)){
                if(row.type==FB_DIRECTORY && row.scanned){files_folder=id;files_selected=files_first=0;}
                else {files_detail=id;modal=18;}
            }
        }
        return;
    }
    if(modal==16){
        if(b&UI_CIRCLE){modal=15;apps_details=-1;notice[0]=0;}
        return;
    }
    if(modal==15){
        if(b&UI_CIRCLE){modal=0;notice[0]=0;return;}
        apps_refresh();
        if(b&(UI_LEFT|UI_RIGHT)){
            apps_storage=(apps_storage+((b&UI_LEFT)?3:1))%4;
            apps_selected=apps_first=apps_visible=0;notice[0]=0;apps_refresh();return;
        }
        if(b&UI_TRIANGLE){apps_status=(apps_status+1)%5;apps_selected=apps_first=apps_visible=0;notice[0]=0;apps_refresh();return;}
        if(b&UI_SQUARE){char error[192]="";if(!apps_query_start(error,sizeof(error)))snprintf(notice,sizeof(notice),"%s",error);else notice[0]=0;return;}
        if((b&UI_UP) && apps_selected)apps_selected--;
        if((b&UI_DOWN) && apps_selected+1<apps_visible)apps_selected++;
        if((b&UI_CROSS) && apps_visible){apps_details=apps_map[apps_selected];modal=16;notice[0]=0;}
        return;
    }
    if(modal==14){
        if(b&UI_CIRCLE){modal=0;notice[0]=0;return;}
        if(b&(UI_LEFT|UI_RIGHT))diagnostic_page=!diagnostic_page;
        if(b&UI_CROSS){diagnostics_collect(&diagnostic_snapshot);log_line("diagnostics: local preview refreshed");}
        return;
    }
    if(modal==11){
        list_import_view_t view;list_import_snapshot(&view,import_first);
        if(b&UI_CIRCLE){list_import_cancel();modal=0;notice[0]=0;return;}
        if(view.state==LIST_PREVIEW){
            if((b&UI_UP) && import_first)import_first--;
            if((b&UI_DOWN) && import_first+1<view.added)import_first++;
            if(b&UI_LEFT)import_choice=0;
            if(b&UI_RIGHT)import_choice=1;
            if(b&UI_SQUARE)import_consent=!import_consent;
            if(b&UI_CROSS){
                if(!import_choice){list_import_cancel();modal=0;notice[0]=0;}
                else if(!import_consent)snprintf(notice,sizeof(notice),"Marque a confirmação com Quadrado antes de importar.");
                else{char error[192]="";list_import_confirm(error,sizeof(error));notice[0]=0;import_consent=import_choice=0;}
            }
        }else if((view.state==LIST_DONE || view.state==LIST_ERROR) && (b&UI_CROSS)){
            int done=view.state==LIST_DONE;list_import_cancel();modal=0;notice[0]=0;
            if(done){page=0;content=1;selected=0;snprintf(notice,sizeof(notice),"Lista importada. Selecione um link para preparar o download.");}
        }
        return;
    }
    if(modal==7 || modal==9 || modal==13){source_input(b);return;}
    if(modal==6){download_actions_input(b);return;}
    if(modal==5){native_cleanup_input(b);if(!native_cleanup_get()->view)modal=0;return;}
    if(modal==4){native_install_input(b);if(!native_install_get()->view)modal=0;return;}
    if(!modal && page==2 && (b&UI_TRIANGLE)){native_install_status();modal=4;notice[0]=0;return;}
    if (modal == 3)
    {
        if (b & UI_CIRCLE)
        {
            modal = 0;
            return;
        }
        if (b & UI_UP)
            drive_selected = (drive_selected + DRIVES_COUNT - 1) % DRIVES_COUNT;
        if (b & UI_DOWN)
            drive_selected = (drive_selected + 1) % DRIVES_COUNT;
        if (b & UI_SQUARE)
        {
            refresh_drives();
            notice[0] = 0;
        }
        if ((b & UI_CROSS) && drive_selected > 0)
        {
            char error[192] = "";
            int ok = drives_verify(drive_list[drive_selected].id, error, sizeof(error));
            snprintf(notice, sizeof(notice), "%s",
                     ok ? (drive_list[drive_selected].runtime.ready ? "Escrita e leitura no descritor de teste passaram." : "Pasta verificada: escrita, leitura e limpeza passaram.") : error);
            refresh_drives();
        }
        return;
    }
    if (!modal && (b & UI_OPTIONS))
    {
        drive_selected = 1;
        refresh_drives();
        notice[0] = 0;
        modal = 3;
        return;
    }

    if (modal == 1 || modal == 8 || modal == 10 || modal == 12)
    {
        int total = (int)strlen(keys);
        if (b & UI_CIRCLE)
        {
            log_line("native-catalog: keyboard closed without saving");
            notice[0] = 0;
            modal = (modal==8 || modal==12)?7:0;
            return;
        }
        if (b & UI_LEFT)
            key = (key + total - 1) % total;
        if (b & UI_RIGHT)
            key = (key + 1) % total;
        if (b & UI_UP)
            key = (key + total - 12) % total;
        if (b & UI_DOWN)
            key = (key + 12) % total;
        size_t len = strlen(input);
        if ((b & UI_SQUARE) && len){
            size_t at=len-1;while(at && ((unsigned char)input[at]&0xc0)==0x80)at--;
            input[at]=0;
        }
        size_t cap=modal==8?CATALOG_NAME:sizeof(input);
        if(modal==8 && (b&UI_TRIANGLE) && strlen(input)+1<cap)strcat(input," ");
        len=strlen(input);
        if ((b & UI_CROSS) && len + 1 < cap)
        {
            input[len] = keys[key];
            input[len + 1] = 0;
        }
        if (b & UI_OPTIONS)
        {
            char err[192] = "";
            if(modal==12){
                if(!catalog_url_valid(input)){snprintf(notice,sizeof(notice),"Use um link HTTP ou HTTPS sem espaços, usuário ou senha.");return;}
                snprintf(source_pending,sizeof(source_pending),"%s",input);
                modal=13;source_remove_choice=source_consent=source_url_first=0;notice[0]=0;
                log_line("native-catalog: URL review opened");return;
            }
            if(modal==10){
                if(list_import_start(input,err,sizeof(err))){modal=11;import_choice=import_consent=import_first=0;notice[0]=0;}
                else snprintf(notice,sizeof(notice),"%s",err);
                return;
            }
            if(modal==8){
                if(catalog_rename_checked(&source_entry,input,err,sizeof(err))){
                    modal=0;source_focus();snprintf(notice,sizeof(notice),"Nome da fonte salvo. O link foi preservado.");
                    log_line("native-catalog: source renamed");
                }else{snprintf(notice,sizeof(notice),"%s",err);log_line("native-catalog: source rename refused");}
                return;
            }
            if (catalog_add(input, "", err, sizeof(err)))
            {
                modal = 0;
                page = 0;
                content = 1;
                selected = catalog_count() - 1;
                /* Deduplication can return an older link; focus that exact URL. */
                for(int i=0;i<catalog_count();i++)
                    if(catalog_get(i,&chosen) && !strcmp(chosen.url,input)){selected=i;break;}
                log_line("native-catalog: link saved count=%d",catalog_count());
                snprintf(notice, sizeof(notice), "Link salvo no PS4. Selecione para preparar o download.");
            }
            else
                snprintf(notice, sizeof(notice), "%s", err);
        }
        return;
    }
    if (modal == 2)
    {
        if(b & (UI_LEFT|UI_RIGHT)) {
            for(int tries=0;tries<3;tries++) {
                destination_selected=(destination_selected+((b&UI_LEFT)?2:1))%3;
                if(!destination_selected){snprintf(download_root,sizeof(download_root),"%s",root);break;}
                if(drive_queue_ready((unsigned)destination_selected-1)) {
                    snprintf(download_root,sizeof(download_root),"/mnt/ext%d/ps4dm/downloads",destination_selected-1);break;
                }
            }
        }
        if (b & UI_CIRCLE)
        {
            modal = 0;
            return;
        }
        if (b & UI_CROSS)
        {
            char err[192] = "";
            int id = dl_add(chosen.url, download_root, "", 8, 0, NULL, err, sizeof(err));
            if (id)
            {
                modal = 0;
                page = 2;
                selected = 0;
                content = 1;
                snprintf(notice, sizeof(notice), "Download adicionado à fila.");
            }
            else
                snprintf(notice, sizeof(notice), "%s", err);
        }
        return;
    }
    if (b & UI_CIRCLE)
    {
        content = 0;
        return;
    }
    if (b & (UI_L1 | UI_R1))
    {
        page = (page + ((b & UI_L1) ? 3 : 1)) % 4;
        selected = 0;
        content = 0;
        notice[0] = 0;
        return;
    }
    if (!content)
    {
        if (b & UI_LEFT)
        {
            page = (page + 3) % 4;
            selected = 0;
        }
        if (b & UI_RIGHT)
        {
            page = (page + 1) % 4;
            selected = 0;
        }
        if (b & (UI_DOWN | UI_CROSS))
            content = 1;
    }
    else
    {
        if (page == 0)
        {
            if (b & UI_UP)
                content = 0;
            int count = catalog_count();
            if (b & UI_LEFT)
                selected = selected ? selected - 1 : count;
            if (b & UI_RIGHT)
                selected = (selected + 1) % (count + 1);
            if(b & UI_SQUARE){
                if(catalog_get(selected,&chosen))source_menu_open(&chosen);
                else snprintf(notice,sizeof(notice),"Selecione uma fonte cadastrada para gerenciar.");
                return;
            }
            if (b & UI_CROSS)
            {
                if (selected >= count)
                {
                    modal = 1;
                    key = 0;
                    snprintf(input, sizeof(input), "https://");
                    notice[0] = 0;
                }
                else if (catalog_get(selected, &chosen))
                {
                    modal = 2;
                    notice[0] = 0;
                }
            }
        }
        else if (page == 1)
        {
            if (b & (UI_LEFT | UI_RIGHT))
            {
                pkg_filter = (pkg_filter + ((b & UI_LEFT) ? 2 : 1)) % 3;
                selected = 0;notice[0] = 0;
                log_line("native-library: filter=%d",pkg_filter);
            }
            if (b & UI_UP) {if(selected)selected--;else content=0;}
            if (b & UI_DOWN) selected++;
            jb_t snapshot;
            if(dl_snapshot(&snapshot)){
                int count=library_count(snapshot.buf);
                if(selected>=count)selected=count?count-1:0;
                if(b & (UI_CROSS | UI_SQUARE)){
                    const char *item=library_item(snapshot.buf,selected);
                    if(item){
                        if(json_bool(item,"delete_pending",0))snprintf(notice,sizeof(notice),"Conteúdo liberado. Reabra o Caramelo com o mesmo HD para concluir a limpeza.");
                        else open_download_actions(item);
                    }
                }
            }
            jb_free(&snapshot);
        }
        else if (page == 2)
        {
            if (b & UI_UP)
            {
                if (selected)
                    selected--;
                else
                    content = 0;
            }
            if (b & UI_DOWN)
                selected++;
            if ((b & UI_CROSS) || (page==2 && (b&(UI_SQUARE|UI_L2))))
            {
                jb_t snapshot;
                int ok = dl_snapshot(&snapshot);
                const char *p = ok ? json_get(snapshot.buf, "downloads") : NULL,
                           *item;
                int at = 0;
                while ((p = json_next(p, &item)) != NULL)
                {
                    if (at++ != selected)
                        continue;
                    {
                        int id = (int)json_num(item, "id", 0);
                        char status[24] = "";
                        json_str(item, "state", status, sizeof(status));
                        if(b&UI_L2){native_install_test_cleanup_prepare(id);modal=4;notice[0]=0;}
                        else if (!strcmp(status,"done"))open_download_actions(item);
                        else if(b&UI_SQUARE)snprintf(notice,sizeof(notice),"As ações do arquivo ficam disponíveis ao concluir o download.");
                        else if (!strcmp(status, "paused"))
                            dl_resume(id);
                        else if (!strcmp(status, "failed"))
                            dl_retry(id, -1);
                        else if (!strcmp(status, "running") || !strcmp(status, "queued"))
                            dl_pause(id);
                    }
                    break;
                }
                jb_free(&snapshot);
            }
        }
        else if (page == 3)
        {
            if(b & UI_UP){if(selected)selected--;else content=0;}
            if((b & UI_DOWN) && selected<7)selected++;
            if(b & UI_CROSS){
                notice[0]=0;
                if(selected==0){
                    drive_selected=1;refresh_drives();modal=3;
                    log_line("native-settings: storage opened");
                }else if(selected==1){
                    modal=1;key=0;snprintf(input,sizeof(input),"https://");
                    log_line("native-settings: link keyboard opened");
                }else if(selected==2){
                    page=1;content=1;selected=0;pkg_filter=0;
                    log_line("native-settings: library opened");
                }else if(selected==3){
                    page=0;content=1;selected=0;
                    snprintf(notice,sizeof(notice),"Selecione uma fonte e pressione Quadrado para gerenciar.");
                    log_line("native-settings: sources opened");
                }else if(selected==4){
                    modal=10;key=0;snprintf(input,sizeof(input),"https://");
                    log_line("list-import: URL keyboard opened");
                }else if(selected==5){
                    diagnostics_collect(&diagnostic_snapshot);diagnostic_page=0;modal=14;
                    log_line("diagnostics: local preview opened");
                }else if(selected==6){
                    apps_first=apps_selected=apps_storage=apps_status=apps_visible=0;apps_details=-1;modal=15;notice[0]=0;log_line("apps: read-only catalog opened count=%d",apps_count());
                }else{
                    files_slot=files_folder=files_selected=files_first=files_count=files_filter=0;files_detail=-1;modal=17;
                    log_line("file-browser: read-only view opened");
                }
            }
        }
    }
    if ((b & UI_TRIANGLE) && page == 0)
    {
        modal = 1;
        key = 0;
        snprintf(input, sizeof(input), "https://");
        notice[0] = 0;
    }
}
static void home(void)
{
    int count = catalog_count();
    if (selected > count)
        selected = count;
    catalog_entry_t entry;
    int has = selected < count && catalog_get(selected, &entry);
    text(96, 175, 26, FOCUS, has ? "Link selecionado" : "Catálogo de downloads", 900);
    if (has)
    {
        text(96, 242, 55, WHITE, entry.name, 890);
        text(96, 345, 27, MUTED, "Baixe diretamente para a pasta do PS4.", 900);
    }
    else
    {
        text(96, 242, 66, WHITE, "Sua biblioteca", 900);
        text(96, 325, 66, WHITE, "começa com um link.", 900);
        text(96, 427, 27, MUTED, "Adicione um link ou envie a lista pela página web.", 930);
    }
    button(96, 505, has ? 350 : 290, has ? "Preparar download" : "Adicionar link", content);
    text(96, 585, 22, MUTED, has?"X: preparar download / Quadrado: gerenciar fonte":"HTTP / HTTPS / Certificados verificados", 900);
    rect(1110, 190, 650, 420, 0x080d16);
    logo(1220, 200, 400);
    text(96, 675, 32, WHITE, "Seus links de PKGs", 800);
    char amount[48];
    snprintf(amount, sizeof(amount), "%d links", count);
    text(440, 683, 22, MUTED, amount, 200);
    int start = selected > 5 ? selected - 5 : 0;
    for (int slot = 0; slot < 7 && start + slot <= count; slot++)
    {
        int i = start + slot, x = 96 + slot * 245;
        uint32_t c = content && selected == i ? FOCUS : 0x26364d;
        rect(x, 738, 214, 165, i == count ? PANEL : 0x0b1e39);
        border(x, 738, 214, 165, c);
        if (i == count)
            text(x + 80, 775, 56, FOCUS, "+", 100);
        else
        {
            text(x + 55, 765, 46, FOCUS, ".pkg", 150);
        }
        char name[CATALOG_NAME] = "Adicionar link";
        if (i < count && catalog_get(i, &entry))
            snprintf(name, sizeof(name), "%s", entry.name);
        text(x, 922, 22, WHITE, name, 220);
    }
}
static void downloads(void)
{
    text(96, 180, 48, WHITE, "Downloads", 1000);
    text(96, 246, 24, WHITE, "Download concluído significa arquivo salvo. A instalação é outra etapa.", 1700);
    text(96, 286, 21, MUTED, "X: ações / pausar / retomar    Triângulo: instalação    L2: teste CRML00003", 1700);
    jb_t b;
    int count = 0;
    selected_dl = 0;
    if (dl_snapshot(&b))
    {
        const char *p = json_get(b.buf, "downloads"), *item;
        /* Count before layout, so selection is clamped after remote changes. */
        const char *scan = p;
        while ((scan = json_next(scan, &item)) != NULL)
            count++;
        if (selected >= count)
            selected = count ? count - 1 : 0;
        int i = 0;
        while ((p = json_next(p, &item)) != NULL)
        {
            if (i == selected)
            {
                selected_dl = (int)json_num(item, "id", 0);
                json_str(item, "state", dl_state, sizeof(dl_state));
            }
            int visible = i - selected + ((selected > 4) ? 4 : selected);
            if (visible >= 0 && visible < 6)
            {
                int y = 340 + visible * 100;
                char name[256] = "", state[24] = "", done[48], total[48], meta[160];
                json_str(item, "name", name, sizeof(name));
                json_str(item, "state", state, sizeof(state));
                size_text(done, sizeof(done), json_num(item, "done", 0));
                size_text(total, sizeof(total), json_num(item, "size", -1));
                if (i == selected && content)
                {
                    rect(90, y - 5, 1740, 94, PANEL);
                    border(90, y - 5, 1740, 94, FOCUS);
                }
                char title[320];snprintf(title,sizeof(title),"Tarefa %d   %s",(int)json_num(item,"id",0),name[0]?name:"Verificando arquivo...");
                text(112, y, 28, WHITE, title, 1330);
                if(i==selected && content && !strcmp(state,"done"))button(1490,y+5,285,"X  Ações",1);
                snprintf(meta, sizeof(meta), "%s / %s   %s", done, total, json_bool(item,"delete_pending",0)?"Limpeza pendente":state_label(state));
                text(112, y + 43, 22, MUTED, meta, 1700);
            }
            i++;
        }
    }
    jb_free(&b);
    if (!count)
        text(96, 355, 30, MUTED, "Nenhum download na fila. Volte ao Início para adicionar um link.", 1700);
}
static void files(void)
{
    text(96,180,48,WHITE,"PKGs Baixados",1500);
    text(96,246,24,WHITE,"Pacotes baixados pelo Caramelo. Escolha um arquivo para ver as ações.",1700);
    const char *filters[]={"Todos","Interno","HD estendido"};
    for(int i=0;i<3;i++)button(96+i*315,294,295,filters[i],pkg_filter==i);
    jb_t b;int count=0,loaded=dl_snapshot(&b);
    if(loaded){
        count=library_count(b.buf);
        if(selected>=count)selected=count?count-1:0;
        char summary[96];snprintf(summary,sizeof(summary),count==1?"%d pacote neste filtro":"%d pacotes neste filtro",count);
        text(1195,306,22,MUTED,summary,590);
        const char *p=json_get(b.buf,"downloads"),*item;int i=0;
        while((p=json_next(p,&item))!=NULL){
            if(!library_matches(item))continue;
            int visible=i-selected+((selected>3)?3:selected);
            if(visible>=0 && visible<5){
                int y=390+visible*100;char name[256]="",size[48],title[320],meta[180];
                json_str(item,"name",name,sizeof(name));size_text(size,sizeof(size),json_num(item,"size",-1));
                if(i==selected && content){rect(90,y-5,1740,94,PANEL);border(90,y-5,1740,94,FOCUS);}
                snprintf(title,sizeof(title),"Tarefa %d   %s",(int)json_num(item,"id",0),name);
                text(112,y,28,WHITE,title,1320);text(1510,y+2,24,WHITE,size,280);
                int pending=json_bool(item,"delete_pending",0);
                snprintf(meta,sizeof(meta),"%s / %s",json_bool(item,"external",0)?"HD estendido":"Armazenamento interno",pending?"Limpeza pendente":"Download concluído");
                text(112,y+43,22,MUTED,meta,1300);
                if(i==selected && content && !pending)text(1510,y+43,22,FOCUS,"X  Ações",280);
            }
            i++;
        }
    }else text(96,390,28,MUTED,"Não foi possível consultar os pacotes. Tente novamente.",1700);
    jb_free(&b);
    if(loaded && !count)text(96,450,28,MUTED,"Nenhum PKG concluído neste filtro. Consulte a aba Downloads.",1700);
    text(96,940,22,MUTED,"Esquerda/direita: filtrar / X: ações / O: voltar ao menu",1700);
    text(96,905,20,MUTED,"Excluir um pacote baixado não remove o aplicativo instalado.",1700);
}
static void settings(void)
{
    text(96,180,48,WHITE,"Configurações",1500);
    const char *names[]={"Armazenamento","Adicionar link de PKG","PKGs Baixados","Gerenciar links","Importar lista de links","Relatório de diagnóstico","Catálogo de aplicativos","Arquivos dos downloads"};
    const char *descriptions[]={"Consultar espaço interno e HD estendido","Salvar um link no catálogo do Início","Abrir ações dos pacotes concluídos","Editar nome, URL ou remover fontes do catálogo","Consultar lista JSON e revisar antes de salvar","Revisar estados e baixar pela página web","Consulta inicial dos pacotes encontrados","Navegar na captura de arquivos, somente leitura"};
    for(int i=0;i<8;i++){
        int y=282+i*78;
        if(content && selected==i){rect(90,y-7,640,78,PANEL);border(90,y-7,640,78,FOCUS);}
        text(112,y,28,WHITE,names[i],590);
        text(112,y+40,19,MUTED,descriptions[i],590);
    }
    rect(785,290,1035,600,PANEL);
    char version[128];snprintf(version,sizeof(version),"Caramelo PKG %s / build %d",PSDM_VERSION,PSDM_BUILD);
    text(815,320,30,WHITE,version,960);
    text(815,403,22,MUTED,"Pasta interna dos downloads",960);
    text(815,443,25,WHITE,root,960);
    text(815,525,22,MUTED,"Acesso pelo computador e smartphone",960);
    text(815,565,28,FOCUS,address,960);
    text(815,665,23,WHITE,"O destino do download é escolhido para cada pacote.",960);
    text(815,713,22,MUTED,"O PS4 escolhe onde instalar os aplicativos.",960);
    text(815,761,22,MUTED,"Excluir um PKG baixado preserva o aplicativo instalado.",960);
    text(96,930,22,MUTED,"Cima/baixo: escolher / X: abrir / O: voltar ao menu",1700);
}
/* Wrap full UTF-8 package names using the renderer's glyph advances. */
static void apps_title(const char *name)
{
    const unsigned char *p=(const unsigned char *)name;
    for(int row=0;row<5 && *p;row++){
        const unsigned char *start=p;int width=0;
        while(*p){const unsigned char *next=p;unsigned index=cp_next(&next)-32;
            int step=(int)(data[4+index*2]|((unsigned)data[5+index*2]<<8))*24/40;
            if(width+step>1400)break;
            width+=step;p=next;
        }
        char line[256];size_t len=(size_t)(p-start);if(len>=sizeof(line))len=sizeof(line)-1;
        memcpy(line,start,len);line[len]=0;text(225,250+row*30,24,WHITE,line,1400);
    }
}
static void apps_details_screen(void)
{
    apps_refresh();char line[256],size[48];
    text(225,185,38,WHITE,"Detalhes do aplicativo",1400);
    if(apps_details<0 || apps_details>=apps_total){text(225,280,27,MUTED,"Candidato indisponível. O: voltar ao catálogo.",1400);return;}
    const apps_entry_t *e=&apps_rows[apps_details];
    apps_title(e->metadata_ok?e->package.title:e->title_id);
    snprintf(line,sizeof(line),"TITLE_ID: %.9s     Origem: %s",e->title_id,e->source>=0 && e->source<3?apps_storage_names[e->source+1]:"Desconhecida");text(225,410,26,FOCUS,line,1400);
    snprintf(line,sizeof(line),"Registro: %s",apps_status_names[apps_registration(e)]);text(225,463,26,WHITE,line,1400);
    if(e->metadata_ok){
        size_text(size,sizeof(size),(long long)e->package.size);
        snprintf(line,sizeof(line),"Versão: %.15s     Tamanho do pacote: %s",e->package.app_version,size);text(225,516,25,WHITE,line,1400);
        snprintf(line,sizeof(line),"Categoria: %.7s     Conteúdo: %.36s",e->package.category,e->package.content_id);text(225,569,23,MUTED,line,1400);
    }else{snprintf(line,sizeof(line),"Metadados indisponíveis (errno %d). Isso não comprova corrupção.",e->error);text(225,516,24,MUTED,line,1400);}
    snprintf(line,sizeof(line),"Consulta: 0x%08x     TITLE_ID duplicado: %s",(unsigned)e->registration_error,e->duplicate?"sim, em mais de uma origem":"não");text(225,632,23,MUTED,line,1400);
    text(225,712,22,MUTED,"Captura de diretórios/metadados feita ao abrir o Caramelo.",1400);
    text(225,754,22,MUTED,"Tamanho do pacote não representa todo o espaço instalado.",1400);
    text(225,796,22,MUTED,"Registro não comprova integridade, licença ou abertura.",1400);
    text(225,883,23,FOCUS,"Somente leitura / O: voltar ao catálogo com os mesmos filtros",1400);
}
static void apps_screen(void)
{
    apps_refresh();char line[256];int opened=0;
    text(225,185,38,WHITE,"Catálogo de aplicativos",1400);
    for(int i=0;i<APPS_ROOTS;i++){apps_root_t root;apps_root(i,&root);opened+=root.opened;}
    snprintf(line,sizeof(line),"%d de %d candidatos / %d de 3 diretórios consultados",apps_visible,apps_total,opened);text(225,245,25,FOCUS,line,1400);
    snprintf(line,sizeof(line),"Armazenamento: %s     Registro: %s",apps_storage_names[apps_storage],apps_status_names[apps_status]);text(225,291,24,WHITE,line,1400);
    if(!strcmp(apps_summary.state,"idle"))snprintf(line,sizeof(line),"Registro ainda não consultado. Quadrado: consultar todos os candidatos.");
    else snprintf(line,sizeof(line),"Registro: %d reconhecidos / %d não reconhecidos / %d erros%s",apps_summary.recognized,apps_summary.absent,apps_summary.errors,apps_summary.busy?" / consultando":"");
    text(225,335,21,MUTED,line,1400);
    if(!apps_visible){
        const char *empty=!apps_total?"Nenhum candidato disponível nos diretórios consultados.":"Nenhum candidato corresponde aos filtros. Altere os filtros para continuar.";
        text(225,465,25,WHITE,empty,1400);
    }
    for(int i=0;i<5 && apps_first+i<apps_visible;i++){
        int at=apps_first+i,y=391+i*76;const apps_entry_t *e=&apps_rows[apps_map[at]];char size[48];
        if(at==apps_selected){rect(212,y-6,1505,72,PANEL);border(212,y-6,1505,72,FOCUS);}
        text(230,y,25,WHITE,e->metadata_ok?e->package.title:e->title_id,1410);
        size_text(size,sizeof(size),e->metadata_ok?(long long)e->package.size:-1);
        snprintf(line,sizeof(line),"%.9s / %s / v%.15s / %s%s%s",e->title_id,e->source>=0 && e->source<3?apps_storage_names[e->source+1]:"?",e->metadata_ok?e->package.app_version:"?",size,e->metadata_ok?"":" / sem metadados",e->duplicate?" / ID duplicado":"");text(230,y+34,19,MUTED,line,1040);
        text(1310,y+34,19,e->registration_checked?FOCUS:MUTED,apps_status_names[apps_registration(e)],390);
    }
    snprintf(line,sizeof(line),"Seleção %d/%d. Registro não comprova integridade, licença ou abertura.",apps_visible?apps_selected+1:0,apps_visible);text(225,807,20,MUTED,line,1400);
    text(225,847,21,FOCUS,"Esquerda/direita: armazenamento / Triângulo: reconhecimento",1400);
    text(225,887,21,FOCUS,"Cima/baixo: escolher / X: detalhes / Quadrado: consultar todos / O: voltar",1400);
}
static void files_details_screen(void)
{
    fb_entry_t e;char line[256],size[48];
    text(225,185,38,WHITE,"Detalhes do arquivo",1400);
    if(!file_browser_get(files_slot,files_detail,&e)){text(225,280,27,MUTED,"Entrada não capturada. O: voltar.",1400);return;}
    apps_title(e.name);
    text(225,410,25,FOCUS,files_names[files_slot],1400);
    snprintf(line,sizeof(line),"Tipo: %s",files_types[e.type]);text(225,465,25,WHITE,line,1400);
    size_text(size,sizeof(size),e.type==FB_FILE?e.size:-1);
    snprintf(line,sizeof(line),"Tamanho: %s     Consulta de metadados: errno %d",size,e.error);text(225,520,24,WHITE,line,1400);
    if(e.group==FB_GROUP_QUEUE)snprintf(line,sizeof(line),"Grupo: Da fila / Tarefa %d (vínculo por caminho)",e.queue_id);
    else snprintf(line,sizeof(line),"Grupo: %s",e.group?files_groups[e.group]:"Pasta");
    text(225,573,24,FOCUS,line,1400);
    if(e.type==FB_DIRECTORY)text(225,622,22,MUTED,e.limited?"Pasta fora do limite de profundidade/tempo da captura.":"Conteúdo desta pasta não pôde ser capturado.",1400);
    else if(e.type==FB_LINK || e.type==FB_OTHER)text(225,622,22,MUTED,"Esta entrada não é seguida nem aberta pelo gerenciador.",1400);
    text(225,680,22,MUTED,"Vínculo ao abrir não comprova identidade atual ou integridade.",1400);
    text(225,723,22,MUTED,"Padrão auxiliar não significa lixo ou autorização para excluir.",1400);
    text(225,766,22,MUTED,"Nomes físicos; captura fixa. Reabra para atualizar.",1400);
    text(225,883,23,FOCUS,"Somente leitura / O: voltar à mesma pasta e seleção",1400);
}
static void files_screen(void)
{
    files_refresh();fb_root_t state;file_browser_root(files_slot,&state);fb_entry_t folder={0};
    file_browser_get(files_slot,files_folder,&folder);
    char relative[FS_PATH_MAX],line[256];if(!file_browser_relative(files_slot,files_folder,relative,sizeof(relative)))snprintf(relative,sizeof(relative),"/");
    text(225,185,38,WHITE,"Arquivos dos downloads",1400);
    text(225,245,26,FOCUS,files_names[files_slot],1400);
    text(225,291,22,WHITE,relative,1400);
    snprintf(line,sizeof(line),"%d/%d entradas / %s / captura ao abrir, somente leitura",files_count,files_total,files_groups[files_filter]);text(225,335,22,MUTED,line,1400);
    if(!state.available){snprintf(line,sizeof(line),"%s (errno %d).",state.captured?"Pasta indisponível na captura":"Pasta não capturada nesta abertura",state.error);text(225,440,25,WHITE,line,1400);}
    else if(!files_count)text(225,440,25,WHITE,folder.error || !folder.scanned?"Não foi possível listar esta pasta na captura.":files_total?"Nenhuma entrada neste grupo; use Triângulo para trocar.":"Nenhuma entrada capturada nesta pasta.",1400);
    for(int i=0;i<5 && files_first+i<files_count;i++){
        int at=files_first+i,y=391+i*76;fb_entry_t e;file_browser_get(files_slot,files_ids[at],&e);
        if(at==files_selected){rect(212,y-6,1505,72,PANEL);border(212,y-6,1505,72,FOCUS);}
        text(230,y,25,WHITE,e.name,1410);
        char size[48];if(e.type==FB_DIRECTORY)snprintf(size,sizeof(size),"%s",e.scanned?"Conteúdo capturado":"Conteúdo não capturado");else size_text(size,sizeof(size),e.type==FB_FILE?e.size:-1);
        snprintf(line,sizeof(line),"%s / %s / %s%s",files_types[e.type],size,e.group?files_groups[e.group]:"Pasta",e.error?" / metadados incompletos":"");text(230,y+34,20,MUTED,line,1040);
        text(1370,y+34,20,FOCUS,e.type==FB_DIRECTORY && e.scanned?"X  Entrar":"X  Detalhes",300);
    }
    if(folder.error || state.error){snprintf(line,sizeof(line),"Captura parcial: falha de leitura (errno %d).",folder.error?folder.error:state.error);text(225,804,21,FOCUS,line,1400);}
    else if(state.limited || folder.limited)text(225,804,21,FOCUS,"Captura parcial por limite de entradas, profundidade ou tempo.",1400);
    else text(225,804,21,MUTED,"Captura fixa; reabra para atualizar. Nomes físicos, não nomes da fila.",1400);
    text(225,847,21,FOCUS,"Esquerda/direita: armazenamento / Cima/baixo: escolher / X: entrar ou detalhes",1400);
    text(225,887,21,FOCUS,"Triângulo: grupo / O: subir ou voltar / Pastas sempre visíveis",1400);
}
static void diagnostic_screen(void)
{
    diagnostic_t *d=&diagnostic_snapshot;char line[256];
    text(225,185,40,WHITE,"Relatório de diagnóstico",1400);
    snprintf(line,sizeof(line),"Caramelo %s / b%d    Página %d de 2",PSDM_VERSION,PSDM_BUILD,diagnostic_page+1);
    text(225,250,25,FOCUS,line,1400);
    if(!diagnostic_page){
        snprintf(line,sizeof(line),"Fontes: %d / Tarefas: %d%s",d->sources,d->total,d->queue_available?"":" (fila indisponível)");text(225,330,27,WHITE,line,1400);
        snprintf(line,sizeof(line),"Concluídas: %d / Pausadas: %d / Falharam: %d",d->done,d->paused,d->failed);text(225,390,26,WHITE,line,1400);
        snprintf(line,sizeof(line),"Ativas ou aguardando: %d / Outros estados: %d",d->active,d->other);text(225,450,25,MUTED,line,1400);
        snprintf(line,sizeof(line),"Limpezas pendentes: %d",d->pending_delete);text(225,510,25,MUTED,line,1400);
        snprintf(line,sizeof(line),"Interface: %s / Vídeo: 0x%08x / Controle: 0x%08x",d->native_available?"disponível":"indisponível",(unsigned)d->video_error,(unsigned)d->pad_error);text(225,570,24,WHITE,line,1400);
        snprintf(line,sizeof(line),"Instalador: %.23s / Ocupado: %s / Código: %.15s",d->installer_state,d->installer_busy?"sim":"não",d->installer_error);text(225,630,24,WHITE,line,1400);
        snprintf(line,sizeof(line),"Erros TLS: %d / Páginas HTML: %d / TLS sem verificação: %d",d->cert_errors,d->page_errors,d->insecure_tasks);text(225,690,24,MUTED,line,1400);
    }else{
        const char *names[]={"Interno","HD estendido 1","HD estendido 2"};
        for(int i=0;i<DIAGNOSTIC_VOLUMES;i++){
            diagnostic_volume_t *v=&d->volumes[i];int y=320+i*140;char free[48],total[48];size_text(free,sizeof(free),v->free);size_text(total,sizeof(total),v->total);
            snprintf(line,sizeof(line),"%s: %s / %s livres de %s",names[i],v->present?"detectado":"não detectado",free,total);text(225,y,25,WHITE,line,1400);
            snprintf(line,sizeof(line),"Estado: %.31s / errno: %d / Teste explícito: %.23s (%d)",v->status,v->error,v->write_test,v->write_error);text(225,y+45,22,MUTED,line,1400);
            if(!i)snprintf(line,sizeof(line),"Consulta interna de capacidade; nenhum novo teste de escrita.");
            else if(!v->present)snprintf(line,sizeof(line),"Volume ausente nesta abertura. Conecte antes de reabrir o Caramelo.");
            else snprintf(line,sizeof(line),"Teste inicial: %s / Em uso: %s / Escrita validada: %s",v->startup_passed?"passou":v->startup_attempted?"falhou":"não executado",v->runtime_ready?"preparado":"indisponível",v->runtime_verified?"sim":"não");
            text(225,y+80,21,MUTED,line,1400);
        }
        text(225,750,23,MUTED,"A consulta não executa um novo teste de escrita ou instalação.",1400);
    }
    text(225,810,22,WHITE,"Sem nomes, links, caminhos ou log bruto. Nenhum envio automático.",1400);
    text(225,850,22,MUTED,"Baixe o JSON em Configurações na página web e revise antes de compartilhar.",1400);
    text(225,900,21,FOCUS,"Esquerda/direita: página / X: atualizar / O: voltar",1400);
}
static void storage_screen(void)
{
    text(225, 185, 40, WHITE, "Armazenamento", 1400);
    for (int i = 0; i < DRIVES_COUNT; i++)
    {
        drive_info_t *d = &drive_list[i];
        int y = 270 + i * 175;
        if (i == drive_selected)
        {
            rect(215, y - 4, 1490, 156, PANEL);
            border(215, y - 4, 1490, 156, FOCUS);
        }
        text(240, y, 28, WHITE, d->name, 650);
        text(920, y + 4, 21, MUTED, d->path, 740);
        char free[48], total[48], line[180];
        size_text(free, sizeof(free), d->free);
        size_text(total, sizeof(total), d->total);
        snprintf(line, sizeof(line), "Livre: %s     Total: %s", free, total);
        text(240, y + 48, 24, FOCUS, line, 1400);
        const char *state = !strcmp(d->status, "not_detected_at_start") ? "Não detectado ao abrir o aplicativo"
                            : !strcmp(d->status, "diagnostic_only") ? "Consulta preservada; escrita bloqueada"
                            : !strcmp(d->status, "available")           ? "Volume detectado"
                            : !strcmp(d->status, "not_connected")     ? "Não conectado"
                            : !strcmp(d->status, "permission_denied") ? "Consulta recusada pelo console"
                            : !strcmp(d->status, "mount_unverified")  ? "Montagem não confirmada"
                            : !strcmp(d->status, "read_only")         ? "Somente leitura"
                                                                      : "Consulta indisponível";
        if(d->runtime.ready)state=d->runtime.verified?"Escrita em uso passou no arquivo de teste":"Descritor reservado; X testa escrita em uso";
        if (d->stage[0])
            snprintf(line, sizeof(line), "%s / %s / errno %d", state, d->stage, d->error);
        else
            snprintf(line, sizeof(line), "%s", state);
        text(240, y + 89, 22, MUTED, line, 1400);
        if (i)
        {
            snprintf(line, sizeof(line), "Teste: %s%s%s / errno %d",
                     !strcmp(d->test, "passed")   ? "passou"
                     : !strcmp(d->test, "failed") ? "falhou"
                                                  : "ainda não realizado",
                     d->test_stage[0] ? " / " : "", d->test_stage, d->test_error);
            if (d->boot.attempted)
                snprintf(line,sizeof(line),"Teste inicial/global: %s / %s / errno %d / Em uso: nao validado",
                         d->boot.passed?"passou":"falhou",d->boot.stage,d->boot.error);
            if(d->runtime.ready)
                snprintf(line,sizeof(line),"Inicial: %s / Em uso: %s / Download teste: %s / %lld bytes",
                         d->boot.passed?"passou":"pendente",d->runtime.verified?"passou":"pendente",d->runtime.state,d->runtime.bytes);
            text(240, y + 123, 19, MUTED, line, 1400);
        }
    }
    text(225, 820, 23, WHITE, "X verifica pasta própria / Quadrado atualiza / O volta", 1420);
    text(225, 862, 20, MUTED, "Após verificar, escolha o HD na confirmação do download (esquerda/direita).", 1420);
}
static const char *installation_label(const char *state)
{
    if(!strcmp(state,"running"))return "Instalação em andamento";
    if(!strcmp(state,"starting"))return "Iniciando os serviços";
    if(!strcmp(state,"registering")||!strcmp(state,"registered"))return "Registrando o pacote no PS4";
    if(!strcmp(state,"verifying"))return "Conferindo o resultado no sistema";
    if(!strcmp(state,"system_reported"))return "O sistema reconhece o título";
    if(!strcmp(state,"failed"))return "Instalação não concluída";
    if(!strcmp(state,"cancelled_pending_cleanup"))return "Registro do título pendente";
    if(!strcmp(state,"cancelled_unverified"))return "Conferência do título pendente";
    if(!strcmp(state,"cancelled"))return "Instalação cancelada";
    if(!strcmp(state,"interrupted"))return "Instalação anterior interrompida";
    if(!strcmp(state,"prepared"))return "Aguardando confirmação do pacote";
    if(!strcmp(state,"expired"))return "Confirmação expirada";
    return "Estado da instalação";
}
static void installation_screen(void)
{
    const native_install_t *u=native_install_get();char line[256],size[48],done[48],total[48];
    int cancelled=!u->busy && !strcmp(u->state,"cancelled") && !u->error[0] && u->cancel_transfer_stopped && u->title_checked && !u->title_present;
    int stopped=cancelled || (!u->busy && u->cancel_transfer_stopped && (!strcmp(u->state,"cancelled_pending_cleanup") || !strcmp(u->state,"cancelled_unverified")));
    if(u->view==NINSTALL_TEST_REVIEW){
        text(225,185,40,WHITE,"Remover aplicativo de teste do PS4?",1400);
        text(225,265,32,WHITE,u->test_review.title,1400);
        snprintf(line,sizeof(line),"TITLE ID: CRML00003    Versao: 1.00    Tarefa: %d",u->test_id);text(225,340,26,FOCUS,line,1400);
        text(225,420,26,WHITE,"Remove este aplicativo, esteja instalado ou incompleto.",1400);
        text(225,475,25,MUTED,"O arquivo PKG baixado e a tarefa da fila serao mantidos.",1400);
        text(225,530,24,MUTED,"Acao exclusiva do nosso teste CRML00003. Mantenha o app aberto.",1400);
        snprintf(line,sizeof(line),"[%c] Autorizo remover o aplicativo de teste.   Quadrado: marcar",u->test_consent?'X':' ');text(225,630,24,u->test_consent?FOCUS:WHITE,line,1400);
        button(225,735,270,"Voltar",u->test_choice==0);button(580,735,650,"Remover teste do PS4",u->test_choice==1);
        text(225,825,22,MUTED,"Esquerda/direita: escolher    X: confirmar    O: voltar sem remover",1400);
    }else if(u->view==NINSTALL_TEST_RESULT){
        int absent=!u->test_running && !strcmp(u->test_state,"done") && u->test_checked && !u->test_present;
        text(225,185,40,WHITE,u->message[0]?"Remocao nao iniciada":u->test_running?"Removendo aplicativo de teste":absent?"Titulo de teste ausente no PS4":"Conferir remocao do teste",1400);
        text(225,300,30,FOCUS,"Caramelo - Teste de cancelamento    CRML00003",1400);
        if(!u->message[0])text(225,415,25,WHITE,u->test_running?"Aguarde a consulta final do PS4.":u->test_message,1400);
        text(225,530,25,MUTED,"Esta acao preserva o PKG baixado e a tarefa da fila.",1400);
        if(u->test_journal_warning)text(225,600,23,FOCUS,"Falha ao gravar resultado local. Confira o menu do PS4.",1400);
        text(225,735,23,MUTED,"X / O: fechar painel. Mantenha o Caramelo aberto durante a remocao.",1400);
    }else if(u->view==NINSTALL_REVIEW){
        text(225,185,40,WHITE,"Conferir pacote para instalar",1400);
        text(225,265,34,WHITE,u->review.title,1400);
        snprintf(line,sizeof(line),"TITLE ID: %s",u->review.title_id);text(225,340,28,FOCUS,line,1400);
        snprintf(line,sizeof(line),"Content ID: %s",u->review.content_id);text(225,390,24,MUTED,line,1400);
        size_text(size,sizeof(size),(long long)u->review.size);snprintf(line,sizeof(line),"Versão: %s     Tamanho: %s     Tarefa: %d",u->review.app_version,size,u->review_id);text(225,445,27,WHITE,line,1400);
        text(225,510,23,MUTED,"A assinatura não foi verificada pelo Caramelo.",1400);
        text(225,550,23,MUTED,"O sistema escolhe o destino. Mantenha o Caramelo aberto.",1400);
        text(225,590,22,MUTED,"Apenas aplicativo base novo; sem substituir títulos instalados.",1400);
        snprintf(line,sizeof(line),"[%c] Conferi o pacote e quero instala-lo neste PS4.   Quadrado: marcar",u->consent?'X':' ');text(225,650,24,u->consent?FOCUS:WHITE,line,1400);
        button(225,735,270,"Voltar",u->choice==0);button(580,735,490,"Confirmar e instalar",u->choice==1);
        text(225,825,22,MUTED,"Esquerda/direita: escolher   X: selecionar   O: voltar sem instalar",1400);
    }else if(u->view==NINSTALL_CANCEL || u->view==NINSTALL_ACK){
        text(225,195,40,WHITE,u->view==NINSTALL_CANCEL?"Cancelar esta instalação?":"Conferiu a tarefa no PS4?",1400);
        text(225,305,29,WHITE,u->current.title,1400);
        snprintf(line,sizeof(line),"TITLE ID: %s    Tarefa: %d",u->current.title_id,u->view==NINSTALL_CANCEL?u->cancel_task:u->task_id);text(225,380,25,FOCUS,line,1400);
        if(u->view==NINSTALL_CANCEL){text(225,480,25,MUTED,"O arquivo baixado será preservado. Nenhum aplicativo será desinstalado.",1400);}
        else {text(225,470,25,MUTED,"Confira nas notificações do PS4 se a tarefa terminou ou foi cancelada.",1400);text(225,525,24,MUTED,"Confirme somente depois. Isso libera o bloqueio local do Caramelo.",1400);}
        button(225,710,300,"Voltar",u->choice==0);button(625,710,510,u->view==NINSTALL_CANCEL?"Confirmar cancelamento":"Já conferi no PS4",u->choice==1);
        text(225,825,22,MUTED,"Esquerda/direita: escolher   X: selecionar   O: voltar",1400);
    }else {
        text(225,185,40,WHITE,u->busy && u->cancel_requested && !u->error[0]?"Cancelamento solicitado":installation_label(u->state),1400);
        text(225,270,32,WHITE,u->current.title,1400);
        if(u->current.title_id[0]){snprintf(line,sizeof(line),"TITLE ID: %s    Tarefa: %d",u->current.title_id,u->task_id);text(225,325,25,FOCUS,line,1400);}
        if(stopped){
            text(225,415,34,FOCUS,cancelled?"Cancelamento concluído":"Transferência encerrada",1400);
            text(225,480,26,WHITE,cancelled?"O PS4 não informa registro deste título.":u->title_checked && u->title_present?"O PS4 ainda mantém este título registrado.":"A consulta do registro do título não foi confirmada.",1400);
            text(225,535,24,MUTED,"O cancelamento não excluiu o pacote baixado.",1400);
            if(!cancelled)text(225,685,23,FOCUS,"Confira o ícone do teste no menu do PS4. Substituição continua bloqueada.",1400);
            if(u->error[0])text(225,745,21,WHITE,u->error,1400);
            if(u->total){size_text(done,sizeof(done),(long long)u->bytes);size_text(total,sizeof(total),(long long)u->total);
                snprintf(line,sizeof(line),"Último progresso informado: %s de %s",done,total);text(225,610,24,MUTED,line,1400);}
        }else{
        rect(225,405,1400,16,PANEL);
        if(u->total){double fraction=(double)u->bytes/(double)u->total;if(fraction>1)fraction=1;rect(225,405,(int)(1400*fraction),16,BLUE);
            size_text(done,sizeof(done),(long long)u->bytes);size_text(total,sizeof(total),(long long)u->total);snprintf(line,sizeof(line),"%s / %s    %.1f%%",done,total,fraction*100);}
        else snprintf(line,sizeof(line),"Aguardando o total informado pelo sistema");
        text(225,450,29,WHITE,line,1400);
        snprintf(line,sizeof(line),"Preparação: %d%%    Cópia local: %d%%",u->preparing,u->local_copy);text(225,505,24,MUTED,line,1400);
        if(!strcmp(u->state,"system_reported")){text(225,570,25,FOCUS,"Transferência concluída. Confira a abertura do aplicativo no PS4.",1400);}
        else if(!u->available)text(225,570,24,MUTED,"Instalação disponivel no console PS4.",1400);
        else if(u->busy)text(225,570,24,MUTED,"O fecha apenas este painel. Mantenha o Caramelo aberto.",1400);
        if(u->error[0]){text(225,625,22,WHITE,u->error,1400);text(225,665,22,FOCUS,u->error_code,1400);}
        if(u->busy && u->cancel_requested && !u->error[0])text(225,750,25,FOCUS,"Aguardando confirmação do cancelamento pelo PS4.",1400);
        else if(u->busy && !u->cancel_requested)text(225,750,25,WHITE,"Quadrado: preparar cancelamento da tarefa atual",1400);
        else if(!strcmp(u->state,"interrupted"))text(225,750,25,WHITE,"Quadrado: confirmar conferência manual no PS4",1400);
        }
        text(225,825,23,MUTED,"X / O: voltar ao menu    Triângulo em Downloads: ver instalação",1400);
    }
    if(u->message[0] && !(u->view==NINSTALL_STATUS && stopped && u->status_feedback))text(225,880,21,FOCUS,u->message,1400);
}
static void cleanup_screen(void)
{
    const native_cleanup_t *u=native_cleanup_get();char line[256],size[48];
    text(225,185,40,WHITE,u->view==NCLEAN_REVIEW?"Excluir arquivo baixado?":u->content_released?"Espaço do pacote liberado":"Estado da limpeza",1400);
    text(225,280,32,WHITE,u->file.name,1400);
    if(u->file.id){size_text(size,sizeof(size),u->file.bytes);if(u->file.index<0)snprintf(line,sizeof(line),"Tarefa: %d    Armazenamento interno    Tamanho: %s",u->file.id,size);else snprintf(line,sizeof(line),"Tarefa: %d    HD estendido %d    Tamanho: %s",u->file.id,u->file.index+1,size);text(225,355,26,FOCUS,line,1400);}
    if(u->view==NCLEAN_REVIEW){
        text(225,445,26,WHITE,"Isso apaga somente o arquivo baixado desta tarefa.",1400);
        text(225,495,25,MUTED,"O aplicativo instalado e seus dados serão preservados.",1400);
        text(225,545,24,MUTED,u->file.index<0?"O arquivo interno será removido ao confirmar.":"O espaço é liberado agora; o nome vazio é removido ao reabrir.",1400);
        snprintf(line,sizeof(line),"[%c] Quero excluir este pacote baixado.   Quadrado: marcar",u->consent?'X':' ');text(225,630,25,u->consent?FOCUS:WHITE,line,1400);
        button(225,735,270,"Voltar",u->choice==0);button(580,735,620,"Excluir arquivo baixado",u->choice==1);
        text(225,825,22,MUTED,"Esquerda/direita: escolher    X: selecionar    O: voltar sem excluir",1400);
    }else{
        if(u->content_released && u->file.index<0){text(225,465,25,WHITE,"O pacote baixado foi removido do armazenamento interno.",1400);text(225,525,25,FOCUS,"O aplicativo instalado foi preservado.",1400);}
        else if(u->content_released){text(225,465,25,WHITE,"O conteúdo foi apagado. A limpeza do nome ainda não terminou.",1400);text(225,525,25,FOCUS,"Feche e reabra o Caramelo com o mesmo HD conectado.",1400);}
        text(225,735,24,MUTED,"X / O: voltar à fila. Nenhum aplicativo foi desinstalado.",1400);
    }
    if(u->message[0])text(225,880,21,FOCUS,u->message,1400);
}
static void download_actions_screen(void)
{
    char line[256],size[48];const download_file_t *f=&download_actions.file;
    text(225,185,40,WHITE,"Arquivo baixado: escolha uma ação",1400);
    text(225,275,30,WHITE,f->name,1400);
    size_text(size,sizeof(size),f->bytes);snprintf(line,sizeof(line),"Tarefa %d    %s    %s",f->id,size,f->external?"HD estendido":"Armazenamento interno");
    text(225,345,26,FOCUS,line,1400);
    text(225,410,25,WHITE,f->delete_pending?"Limpeza pendente. Reabra com o mesmo HD para concluir.":"Download concluído: arquivo salvo. Instalar exige outra confirmação.",1400);
    text(225,465,23,MUTED,"Cada ação abre sua própria revisão antes de qualquer confirmação.",1400);
    button(225,545,1320,"Instalar no PS4",download_actions.choice==0);
    button(225,650,1320,"Excluir arquivo baixado",download_actions.choice==1);
    button(225,755,1320,"Voltar à fila",download_actions.choice==2);
    text(225,845,22,MUTED,"Cima/baixo: escolher    X: abrir revisão    O: voltar sem alterar",1400);
}
void native_ui_draw(uint32_t *pixels)
{
    fb = pixels;
    native_install_refresh();
    rect(0, 0, NATIVE_WIDTH, NATIVE_HEIGHT, 0);
    logo(96, 34, 58);
    text(170, 44, 28, WHITE, "Caramelo PKG", 340);
    text(170, 85, 18, MUTED, "Seu gerenciador no PS4", 360);
    const int xpos[] = {560, 735, 1045, 1290}, widths[] = {125, 250, 200, 280};
    for (int i = 0; i < 4; i++)
    {
        text(xpos[i], 58, 26, i == page ? WHITE : MUTED, tabs[i], 300);
        if (i == page)
            rect(xpos[i], 108, widths[i] - 10, 4, BLUE);
    }
    if (!content)
        border(xpos[page] - 12, 43, widths[page], 75, FOCUS);
    char version[80];
    snprintf(version, sizeof(version), "%s / b%d", PSDM_VERSION, PSDM_BUILD);
    text(1625, 65, 20, MUTED, version, 230);
    if (page == 0)
        home();
    else if (page == 1)
        files();
    else if (page == 2)
        downloads();
    else
        settings();
    if (notice[0] && !modal)
        text(96, 972, 21, FOCUS, notice, 1700);
    rect(96, 1012, 1728, 1, 0x292c35);
    text(96, 1028, 20, MUTED, (page==1 || page==2 || page==3) && !modal && !content?(page==3?"Seta para baixo: entrar nas configurações / X: abrir opção":"Seta para baixo: entrar na lista / X no arquivo: abrir ações"):
         "Direcional / X selecionar / O voltar / L1-R1 menu / OPTIONS armazenamento",
         1270);
    char space[100], amount[48];
    long long free_bytes = fs_free_bytes(root);
    size_text(amount, sizeof(amount), free_bytes);
    snprintf(space, sizeof(space), free_bytes >= 0 ? "%s livres" : "Espaço %s", amount);
    text(1510, 1028, 20, MUTED, space, 330);
    if (modal)
    {
        rect(175, 155, 1570, 800, 0x0c1018);
        border(175, 155, 1570, 800, FOCUS);
        if(modal==18)files_details_screen();
        else if(modal==17)files_screen();
        else if(modal==16)apps_details_screen();
        else if(modal==15)apps_screen();
        else if(modal==14)diagnostic_screen();
        else if(modal==11){
            list_import_view_t view;list_import_snapshot(&view,import_first);
            text(225,185,40,WHITE,"Importar lista de links",1400);
            char summary[192];
            if(view.state==LIST_FETCHING || view.state==LIST_CANCELLING){
                text(225,285,30,WHITE,"Consultando a lista...",1400);
                snprintf(summary,sizeof(summary),"Recebidos: %d bytes / limite: 64 KiB",view.bytes);text(225,350,24,MUTED,summary,1400);
                text(225,440,24,MUTED,"O cancela. O catálogo permanece inalterado até sua confirmação.",1400);
            }else if(view.state==LIST_PREVIEW){
                snprintf(summary,sizeof(summary),"%d novos / %d repetidos / %d links no catálogo após importar",view.added,view.duplicates,view.total);
                text(225,270,25,FOCUS,summary,1400);
                text(225,325,22,MUTED,"Fontes existentes mantidas. Nenhum PKG será baixado automaticamente.",1400);
                if(!view.added)text(225,395,26,WHITE,"Todos os links já estão no catálogo.",1400);
                for(int i=0;i<view.visible;i++){
                    text(225,370+i*55,24,WHITE,view.names[i],1400);
                    text(225,399+i*55,17,MUTED,view.links[i],1400);
                }
                text(225,665,21,MUTED,"Cima/baixo: percorrer os links novos",1400);
                snprintf(summary,sizeof(summary),"[%c] Confirmo adicionar os links desta lista.   Quadrado: marcar",import_consent?'X':' ');
                text(225,710,23,import_consent?FOCUS:WHITE,summary,1400);
                button(225,785,330,"Voltar",!import_choice);button(640,785,700,"Importar lista",import_choice);
            }else{
                text(225,290,30,WHITE,view.state==LIST_DONE?"Importação concluída":"Lista não importada",1400);
                text(225,390,25,MUTED,view.message,1400);
                text(225,520,23,WHITE,"X ou O: voltar",1400);
            }
        }
        else if(modal==13){
            text(225,185,40,WHITE,"Conferir nova URL",1400);
            text(225,260,30,WHITE,source_entry.name,1400);
            char old[HTTP_URL_MAX];snprintf(old,sizeof(old),"%s",source_entry.url);
            char *q=strpbrk(old,"?#");if(q)*q=0;
            text(225,320,22,MUTED,"URL atual (parâmetros ocultos):",1400);
            text(225,355,22,MUTED,old,1400);
            text(225,410,24,WHITE,"Nova URL (cima/baixo para percorrer; parâmetros ocultos):",1400);
            size_t limit=strcspn(source_pending,"?#");
            for(int i=0;i<3;i++){
                size_t at=(size_t)(source_url_first+i)*90;char line[91]="";
                if(at<limit){size_t len=limit-at;if(len>90)len=90;memcpy(line,source_pending+at,len);line[len]=0;}
                text(225,450+i*32,22,FOCUS,line,1400);
            }
            text(225,570,24,MUTED,"Altera só a fonte. Tarefas existentes mantêm a URL anterior.",1400);
            text(225,610,24,MUTED,"Nome, arquivos baixados e aplicativos serão mantidos.",1400);
            char consent[160];snprintf(consent,sizeof(consent),"[%c] Confirmo salvar a nova URL.   Quadrado: marcar",source_consent?'X':' ');
            text(225,675,24,source_consent?FOCUS:WHITE,consent,1400);
            button(225,745,330,"Voltar",!source_remove_choice);button(640,745,700,"Salvar URL",source_remove_choice);
            text(225,850,22,MUTED,"O: editar / X: confirmar a opção selecionada",1400);
        }
        else if(modal==7 || modal==9){
            text(225,185,40,WHITE,modal==7?"Gerenciar fonte":"Remover fonte do catálogo?",1400);
            text(225,270,30,WHITE,source_entry.name,1400);
            char link[HTTP_URL_MAX];snprintf(link,sizeof(link),"%s",source_entry.url);
            char *query=strpbrk(link,"?#");if(query)*query=0;
            text(225,325,22,MUTED,link,1400);
            if(modal==7){
                button(225,410,1280,"Editar nome",source_choice==0);
                button(225,505,1280,"Editar URL",source_choice==1);
                button(225,600,1280,"Remover fonte",source_choice==2);
                button(225,695,1280,"Voltar",source_choice==3);
                text(225,790,23,MUTED,"Cima/baixo: escolher / X: abrir / O: voltar",1400);
            }else{
                text(225,420,27,WHITE,"Remove somente este link da sua lista.",1400);
                text(225,478,25,MUTED,"Downloads, arquivos baixados e aplicativos serão mantidos.",1400);
                char consent[160];snprintf(consent,sizeof(consent),"[%c] Confirmo remover esta fonte.   Quadrado: marcar",source_consent?'X':' ');
                text(225,600,24,source_consent?FOCUS:WHITE,consent,1400);
                button(225,720,330,"Voltar",!source_remove_choice);
                button(640,720,700,"Remover fonte",source_remove_choice);
                text(225,835,22,MUTED,"O cancela / X confirma a opção selecionada",1400);
            }
        }
        else if (modal == 6)
            download_actions_screen();
        else if (modal == 5)
            cleanup_screen();
        else if (modal == 4)
            installation_screen();
        else if (modal == 3)
            storage_screen();
        else if (modal == 1 || modal == 8 || modal == 10 || modal == 12)
        {
            text(225, 185, 40, WHITE, modal==12?"Editar URL da fonte":modal==8?"Editar nome da fonte":modal==10?"URL da lista JSON":"Adicionar link ao PS4", 1400);
            size_t len = strlen(input);
            const char *tail = input + (len > 95 ? len - 95 : 0);
            text(225, 270, 25, FOCUS, tail, 1400);
            int total = (int)strlen(keys);
            for (int i = 0; i < total; i++)
            {
                int x = 225 + (i % 12) * 120, y = 345 + (i / 12) * 65;
                char c[2] = {keys[i], 0};
                rect(x, y, 105, 56, i == key ? BLUE : PANEL);
                text(x + 35, y + 3, 30, WHITE, c, 70);
            }
            text(225, 870, 22, MUTED, modal==12?"X digita / Quadrado apaga / OPTIONS revisa / O cancela":modal==8?"X digita / Quadrado apaga / Triângulo espaço / OPTIONS salva / O cancela":modal==10?"X digita / Quadrado apaga / OPTIONS consulta / O cancela":"X digita / Quadrado apaga / OPTIONS salva / O cancela", 1420);
        }
        else
        {
            text(225, 210, 44, WHITE, "Confirmar download", 1400);
            text(225, 325, 32, WHITE, chosen.name, 1400);
            text(225, 405, 22, MUTED, download_root, 1400);
            text(225,450,21,FOCUS,"Esquerda/direita: destino verificado / X: baixar",1400);
            text(225, 490, 26, MUTED, "8 conexões / Verificação de certificado HTTPS ativada", 1400);
            int external=drive_queue_index(download_root);
            if(external>=0) {
                char slots_text[160];snprintf(slots_text,sizeof(slots_text),"HD: %d reservas livres nesta abertura / sem limite de 64 MiB",drive_queue_available((unsigned)external));
                text(225,550,23,FOCUS,slots_text,1400);
                text(225,590,21,MUTED,"Nome fisico gerado automaticamente; o nome do link fica na fila.",1400);
            }
            text(225,625,22,WHITE,"Baixar salva o arquivo. Para instalar, escolha uma ação em Downloads.",1400);
            button(225, 685, 520, "X   Baixar arquivo", 1);
            text(225, 780, 26, MUTED, "O   Cancelar", 1400);
        }
        if (notice[0])
            text(225, 913, 19, FOCUS, notice, 1400);
    }
}
