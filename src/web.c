#include "folder_fixture.h"
#include "file_browser.h"
#include "web.h"
#include "install_probe.h"
#include "installer.h"
#include "drives.h"
#include "catalog.h"
#include "diagnostics.h"
#include "apps.h"
#include "native_display.h"
#include "dl.h"
#include "fs.h"
#include "history.h"
#include "http.h"
#include "json.h"
#include "log.h"
#include "settings.h"
#include "ui_text.h"
#include "util.h"
#include "version.h"
#include "brand_logo.h" /* supplied logo, embedded independently of the HTML */
#include "web_index.h"  /* generated from web/index.html by tools/embed_web.py */

#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define REPORT_STR_(v) #v
#define REPORT_STR(v) REPORT_STR_(v)
#define PS4DM_REPORT_BUILD REPORT_STR(PSDM_BUILD)

#define LOG_TAIL  32768
#define HEAD_MAX  16384
#define BODY_MAX  (1024 * 1024)
#define MAX_PATHS 256

static struct {
    int fd, port;
    pthread_t thread;
    volatile int running, exit_asked;
    long long started;
    char log_path[200];
    long long phone;            /* when a phone last asked for the state */
} g_web = { .fd = -1 };

static void write_all(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    while (len > 0) {
        ssize_t w = write(fd, p, len);
        if (w <= 0) return;
        p += w;
        len -= (size_t)w;
    }
}

static void respond(int fd, int code, const char *type, const char *extra, const void *body, size_t len)
{
    char hdr[512];
    const char *text = code == 200 ? "OK" : code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 409 ? "Conflict" : "Bad Request";
    int n = snprintf(hdr, sizeof(hdr),
                     "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\n"
                     "X-Content-Type-Options: nosniff\r\n%sConnection: close\r\n\r\n",
                     code, text, type, len, extra ? extra : "");
    write_all(fd, hdr, (size_t)n);
    if (len) write_all(fd, body, len);
}

static void respond_json(int fd, int code, jb_t *b)
{
    if (b->failed) respond(fd, 500, "text/plain", NULL, "out of memory", 13);
    else respond(fd, code, "application/json", NULL, b->buf, b->len);
}

/* {"ok":true} or {"ok":false,"error":"..."} */
static void respond_result(int fd, int ok, const char *err)
{
    jb_t b;
    jb_init(&b);
    if (ok) {
        jb_printf(&b, "{\"ok\":true}");
    } else {
        jb_printf(&b, "{\"ok\":false,\"error\":");
        jb_str(&b, err && err[0] ? err : "not possible now");
        jb_printf(&b, "}");
    }
    respond_json(fd, ok ? 200 : 409, &b);
    jb_free(&b);
}

/* The value of key in a query string, URL-decoded */
static int query_get(const char *query, const char *key, char *out, size_t cap)
{
    size_t klen = strlen(key);
    for (const char *p = query; p && *p;) {
        if (!strncmp(p, key, klen) && p[klen] == '=') {
            p += klen + 1;
            size_t o = 0;
            while (*p && *p != '&' && o + 1 < cap) {
                if (*p == '%' && p[1] && p[2]) {
                    char hex[3] = { p[1], p[2], 0 };
                    out[o++] = (char)strtol(hex, NULL, 16);
                    p += 3;
                } else {
                    out[o++] = *p == '+' ? ' ' : *p;
                    p++;
                }
            }
            out[o] = 0;
            return 1;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return 0;
}

static void send_queue_data(int fd,const char *query)
{
    char value[24];long long total=0;unsigned char data[65536];
    int id=query_get(query,"id",value,sizeof(value))?atoi(value):0;
    int n=dl_external_read(id,0,data,sizeof(data),&total);
    if(n<0){respond_result(fd,0,"Arquivo externo concluido indisponivel.");return;}
    char headers[400];int len=snprintf(headers,sizeof(headers),
        "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %lld\r\n"
        "Content-Disposition: attachment; filename=caramelo-fila-%d.bin\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",total,id);
    write_all(fd,headers,(size_t)len);long long off=0;
    while(n>0){write_all(fd,data,(size_t)n);off+=n;if(off>=total)break;n=dl_external_read(id,off,data,sizeof(data),&total);}
}
static void download_destinations(int fd)
{
    jb_t b;jb_init(&b);fs_roots_json(&b);
    if(b.len>=2 && !b.failed){b.len-=2;b.buf[b.len]=0;}
    int comma=b.len>10;
    for(unsigned i=0;i<2;i++)if(drive_queue_ready(i)) {
        drive_runtime_info_t r;drive_runtime_get(i,&r);char path[4096];snprintf(path,sizeof(path),"%s",r.file);
        char *slash=strrchr(path,'/');if(slash)*slash=0;
        jb_printf(&b,"%s{\"path\":",comma?",":"");jb_str(&b,path);
        jb_printf(&b,",\"free\":%lld,\"total\":-1,\"managed\":true,\"available_slots\":%d,\"max_bytes\":null}",drive_queue_free(i),drive_queue_available(i));comma=1;
    }
    jb_printf(&b,"]}");respond_json(fd,200,&b);jb_free(&b);
}
static void send_runtime_data(int fd,const char *query)
{
    char id[16]="";query_get(query,"id",id,sizeof(id));
    int index=!strcmp(id,"ext0")?0:!strcmp(id,"ext1")?1:-1;
    drive_runtime_info_t info;
    if(index<0){respond_result(fd,0,"HD invalido.");return;}
    drive_runtime_get((unsigned)index,&info);
    if(!info.ready || info.busy || strcmp(info.state,"done")){respond_result(fd,0,"Download de teste nao concluido.");return;}
    char header[512];const char *name=strrchr(info.file,'/');name=name?name+1:"caramelo-teste.bin";
    int n=snprintf(header,sizeof(header),"HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %lld\r\nContent-Disposition: attachment; filename=\"%s\"\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",info.bytes,name);
    write_all(fd,header,(size_t)n);
    unsigned char buffer[65536];long long offset=0;
    while(offset<info.bytes){int got=drive_runtime_read((unsigned)index,offset,buffer,sizeof(buffer));if(got<=0)break;write_all(fd,buffer,(size_t)got);offset+=got;}
}

#define PHONE_MS 6000

static void send_state(int fd, const char *head)
{
    char agent[256];
    if (http_header(head, strlen(head), "User-Agent", agent, sizeof(agent)) &&
        (strstr(agent, "iPhone") || strstr(agent, "Android") || strstr(agent, "Mobile")))
        g_web.phone = now_ms();
    jb_t b;
    char ip[64] = "", address[96] = "";
    if (local_ipv4(ip, sizeof(ip))) snprintf(address, sizeof(address), "http://%s:%d", ip, g_web.port);
    jb_init(&b);
    jb_printf(&b, "{\"version\":\"%s\",\"build\":%d,\"lang\":\"%s\",\"uptime\":%lld,\"roots_loaded\":%d,\"phone\":%s,\"address\":", PSDM_VERSION,
              PSDM_BUILD, ui_lang_code(), (now_ms() - g_web.started) / 1000, http_roots_loaded(),
              g_web.phone && now_ms() - g_web.phone < PHONE_MS ? "true" : "false");
    jb_str(&b, address);
    jb_printf(&b, ",");
    dl_state_json(&b);
    jb_printf(&b, ",");
    settings_json(&b);
    jb_printf(&b, ",");
    fs_job_json(&b);
    jb_printf(&b, ",");
    jb_printf(&b, "\"capabilities\":{\"extract\":false,\"install\":%s},\"platform\":\"%s\"",installer_available()?"true":"false",
#ifdef PS4DM_ORBIS
              "ps4"
#else
              "host"
#endif
    );
    jb_printf(&b, ",\"installer\":");installer_json(&b);
    jb_printf(&b, ",");
    native_display_json(&b);
    jb_printf(&b, "}");
    respond_json(fd, 200, &b);
    jb_free(&b);
}

static void send_log(int fd, const char *query)
{
    static char buf[LOG_TAIL];
    char since_s[24];
    struct stat st;
    long size = stat(g_web.log_path, &st) == 0 ? (long)st.st_size : 0;
    long from = size > LOG_TAIL ? size - LOG_TAIL : 0;
    if (query_get(query, "since", since_s, sizeof(since_s))) {
        long since = atol(since_s);
        if (since >= 0 && since <= size) from = since;
        if (size - from > LOG_TAIL) from = size - LOG_TAIL;
    }
    size_t got = 0;
    FILE *f = fopen(g_web.log_path, "rb");
    if (f) {
        fseek(f, from, SEEK_SET);
        got = fread(buf, 1, sizeof(buf), f);
        fclose(f);
    }
    char extra[64];
    snprintf(extra, sizeof(extra), "X-Log-Offset: %ld\r\n", from + (long)got);
    respond(fd, 200, "text/plain; charset=utf-8", extra, buf, got);
}

/* The strings of a JSON array of strings, copied into one block; returns how many */
static int string_list(const char *arr, char ***out)
{
    const char *p = arr, *item;
    int n = 0;
    char **list = calloc(MAX_PATHS, sizeof(char *));
    if (!list) return 0;
    while (p && n < MAX_PATHS && (p = json_next(p, &item)) != NULL) {
        list[n] = malloc(FS_PATH_MAX);
        if (!list[n] || !json_str_at(item, list[n], FS_PATH_MAX)) {
            free(list[n]);
            break;
        }
        n++;
    }
    *out = list;
    return n;
}

static void free_list(char **list, int n)
{
    for (int i = 0; i < n; i++) free(list[i]);
    free(list);
}

/* The headers given with a link. Returns 1 with *opts set (NULL when none was given), or 0 with err set. */
static int read_opts(const char *body, const http_opts_t **opts, char *err, size_t errn)
{
    static http_opts_t o;
    static char v[sizeof(o.cookie) + 1];
    static const struct { const char *key; char *to; size_t size; } f[] = {
        { "cookie", o.cookie, sizeof(o.cookie) }, { "auth", o.auth, sizeof(o.auth) },
        { "referer", o.referer, sizeof(o.referer) }, { "agent", o.agent, sizeof(o.agent) },
    };
    memset(&o, 0, sizeof(o));
    *opts = NULL;
    for (int i = 0; i < 4; i++) {
        json_str(body, f[i].key, v, sizeof(v));
        if (strlen(v) >= f[i].size) {
            snprintf(err, errn, "the %s is too long", f[i].key);
            return 0;
        }
        snprintf(f[i].to, f[i].size, "%s", v);
        if (v[0]) *opts = &o;
    }
    return 1;
}

static void api_downloads(int fd, const char *method, const char *rest, const char *body)
{
    /* static: one request at a time, and a link can be long */
    static char url[HTTP_URL_MAX];
    char err[192] = "", dir[FS_PATH_MAX], name[256];
    const http_opts_t *opts;
    if (!rest[0]) {
        if (strcmp(method, "POST") != 0) {
            respond(fd, 400, "text/plain", NULL, "use POST", 8);
            return;
        }
        if (!json_str(body, "url", url, sizeof(url)) || !json_str(body, "dir", dir, sizeof(dir))) {
            respond_result(fd, 0, "url and dir are required");
            return;
        }
        json_str(body, "name", name, sizeof(name));
        int id = !read_opts(body, &opts, err, sizeof(err)) ? 0 :
                 dl_add(url, dir, name, (int)json_num(body, "connections", 0), json_bool(body, "insecure", 0), opts, err, sizeof(err));
        if (!id) {
            jb_t b;
            jb_init(&b);
            jb_printf(&b, "{\"ok\":false,\"error\":");
            jb_str(&b, err);
            jb_printf(&b, "}");
            respond_json(fd, 400, &b);
            jb_free(&b);
            return;
        }
        jb_t b;
        jb_init(&b);
        jb_printf(&b, "{\"ok\":true,\"id\":%d}", id);
        respond_json(fd, 200, &b);
        jb_free(&b);
        return;
    }
    int id = atoi(rest);
    const char *action = strchr(rest, '/');
    if (!strcmp(method, "DELETE") && !action) {
        respond_result(fd, dl_remove(id), "no such download");
    } else if(action && !strcmp(action,"/pkg-info") && !strcmp(method,"GET")) {
        pkg_info_t info;
        if(dl_pkg_inspect(id,&info,err,sizeof(err))){jb_t b;jb_init(&b);jb_printf(&b,"{\"ok\":true,\"package\":");pkg_info_json(&info,&b);jb_printf(&b,"}");respond_json(fd,200,&b);jb_free(&b);}
        else respond_result(fd,0,err);
    } else if (strcmp(method, "POST") != 0 || !action) {
        respond(fd, 404, "text/plain", NULL, "not found", 9);
    } else if (!strcmp(action,"/delete-file")) {
        int ok=dl_delete_external(id,err,sizeof(err));
        if(ok){const char *message="{\"ok\":true,\"content_released\":true,\"unlink_on_reopen\":true}";respond(fd,200,"application/json",NULL,message,strlen(message));}
        else respond_result(fd,0,err);
    } else if (!strcmp(action, "/pause")) {
        respond_result(fd, dl_pause(id), NULL);
    } else if (!strcmp(action, "/resume")) {
        respond_result(fd, dl_resume(id), NULL);
    } else if (!strcmp(action, "/retry")) {
        respond_result(fd, dl_retry(id, json_get(body, "insecure") ? json_bool(body, "insecure", 0) : -1), NULL);
    } else if (!strcmp(action, "/url")) {
        int ok = json_str(body, "url", url, sizeof(url)) && read_opts(body, &opts, err, sizeof(err)) &&
                 dl_set_url(id, url, opts, 1, err, sizeof(err));
        respond_result(fd, ok, err[0] ? err : "url is required");
    } else {
        respond(fd, 404, "text/plain", NULL, "not found", 9);
    }
}

static void api_fs(int fd, const char *method, const char *rest, const char *query, const char *body)
{
    char err[192] = "", path[FS_PATH_MAX], name[256], to[FS_PATH_MAX], op[16];
    jb_t b;
    jb_init(&b);
    if (!strcmp(rest, "roots")) {
        fs_roots_json(&b);
        respond_json(fd, 200, &b);
    } else if (!strcmp(rest, "list")) {
        if (!query_get(query, "path", path, sizeof(path)) || !fs_list_json(path, &b, err, sizeof(err)))
            respond_result(fd, 0, err[0] ? err : "path is required");
        else
            respond_json(fd, 200, &b);
    } else if (strcmp(method, "POST") != 0) {
        respond(fd, 400, "text/plain", NULL, "use POST", 8);
    } else if (!strcmp(rest, "mkdir")) {
        respond_result(fd, json_str(body, "path", path, sizeof(path)) && fs_mkdir(path, err, sizeof(err)), err);
    } else if (!strcmp(rest, "rename")) {
        int ok = json_str(body, "path", path, sizeof(path)) && json_str(body, "name", name, sizeof(name)) &&
                 fs_rename(path, name, err, sizeof(err));
        respond_result(fd, ok, err);
    } else if (!strcmp(rest, "paste")) {
        char **list = NULL;
        int n = string_list(json_get(body, "from"), &list);
        int ok = json_str(body, "op", op, sizeof(op)) && json_str(body, "to", to, sizeof(to)) &&
                 (!strcmp(op, "copy") || !strcmp(op, "move")) &&
                 fs_paste(!strcmp(op, "move"), (const char *const *)list, n, to, err, sizeof(err));
        free_list(list, n);
        respond_result(fd, ok, err[0] ? err : "op, from and to are required");
    } else if (!strcmp(rest, "delete")) {
        char **list = NULL;
        int n = string_list(json_get(body, "paths"), &list);
        int ok = fs_delete((const char *const *)list, n, err, sizeof(err));
        free_list(list, n);
        respond_result(fd, ok, err);
    } else if (!strcmp(rest, "job/cancel")) {
        fs_job_cancel();
        respond_result(fd, 1, NULL);
    } else {
        respond(fd, 404, "text/plain", NULL, "not found", 9);
    }
    jb_free(&b);
}

/* Reads the request: head, then a body of Content-Length bytes. Returns the head length or 0. */
static size_t read_request(int fd, char *head, char **body)
{
    size_t n = 0;
    char *end = NULL;
    struct pollfd p = { fd, POLLIN, 0 };
    *body = NULL;
    while (n < HEAD_MAX - 1 && poll(&p, 1, 3000) > 0) {
        ssize_t r = read(fd, head + n, HEAD_MAX - 1 - n);
        if (r <= 0) break;
        n += (size_t)r;
        head[n] = 0;
        if ((end = strstr(head, "\r\n\r\n")) != NULL) break;
    }
    if (!end) return 0;
    size_t head_len = (size_t)(end - head) + 4, have = n - head_len, len = 0;
    for (char *h = head; h < end; h = strstr(h, "\r\n") + 2)
        if (!strncasecmp(h, "Content-Length:", 15)) {
            len = (size_t)strtoul(h + 15, NULL, 10);
            break;
        }
    if (len > BODY_MAX) return 0;
    *body = malloc(len + 1);
    if (!*body) return 0;
    if (have > len) have = len;
    memcpy(*body, head + head_len, have);
    while (have < len && poll(&p, 1, 3000) > 0) {
        ssize_t r = read(fd, *body + have, len - have);
        if (r <= 0) break;
        have += (size_t)r;
    }
    if (have != len) { free(*body); *body = NULL; return 0; }
    (*body)[have] = 0;
    head[head_len] = 0;
    return head_len;
}

/* The API can delete files, so only our own page may call it. A request another site's page makes
 * carries that site's Origin. The host must be an address or localhost, so that a name pointed at
 * the console (DNS rebinding) is not taken for our page. */
static int from_our_page(const char *head)
{
    char host[128], origin[160], ours[160];
    size_t len = strlen(head);
    if (!http_header(head, len, "Host", host, sizeof(host)) || !host[0]) return 0;
    if (host[strspn(host, "0123456789.:")] != 0 && strcmp(host, "localhost") != 0 &&
        strncmp(host, "localhost:", 10) != 0)
        return 0;
    if (!http_header(head, len, "Origin", origin, sizeof(origin))) return 1;
    snprintf(ours, sizeof(ours), "http://%s", host);
    return strcasecmp(origin, ours) == 0;
}

static void handle(int fd)
{
    static char head[HEAD_MAX];
    char *body = NULL;
    if (!read_request(fd, head, &body)) {
        free(body);
        return;
    }
    char method[8], target[2048];
    if (sscanf(head, "%7s %2047s", method, target) != 2) {
        respond(fd, 400, "text/plain", NULL, "bad request", 11);
        free(body);
        return;
    }
    static char none[1];
    char *query = strchr(target, '?');
    if (query) *query++ = 0;
    else query = none;
    if (strcmp(method, "GET") != 0) log_line("web: %s %s", method, target);

    if (!strncmp(target, "/api/", 5) && !from_our_page(head)) {
        log_line("web: %s %s refused: not from our page", method, target);
        respond(fd, 403, "text/plain", NULL, "only the page itself may use the API", 36);
    } else if (!strcmp(target, "/") || !strcmp(target, "/index.html")) {
        respond(fd, 200, "text/html; charset=utf-8", NULL, HTML_INDEX, HTML_INDEX_LEN);
    } else if (!strcmp(target, "/assets/logo.png")) {
        respond(fd, 200, "image/png", NULL, BRAND_LOGO, BRAND_LOGO_LEN);
    } else if (!strcmp(target, "/ping")) {
        respond(fd, 200, "text/plain", "Access-Control-Allow-Origin: *\r\n", "ps4dm-ok", 8);
    } else if (!strcmp(target, "/api/state")) {
        send_state(fd, head);
    } else if (!strcmp(target,"/api/files/fixture") && !strcmp(method,"GET")) {
        jb_t b;jb_init(&b);folder_fixture_json(&b);respond_json(fd,200,&b);jb_free(&b);
    } else if (!strcmp(target,"/api/files/browser") && !strcmp(method,"GET")) {
        jb_t b;jb_init(&b);file_browser_json(&b);respond_json(fd,200,&b);jb_free(&b);
    } else if (!strcmp(target,"/api/apps/check") && !strcmp(method,"POST")) {
        char error[192]="";int ok=apps_query_start(error,sizeof(error));respond_result(fd,ok,error);
    } else if (!strcmp(target,"/api/apps") && !strcmp(method,"GET")) {
        jb_t b;jb_init(&b);apps_json(&b);respond_json(fd,200,&b);jb_free(&b);
    } else if (!strcmp(target,"/api/report") && !strcmp(method,"GET")) {
        diagnostic_t snapshot;diagnostics_collect(&snapshot);jb_t b;jb_init(&b);diagnostics_json(&snapshot,&b);
        if(b.failed)respond(fd,409,"text/plain",NULL,"report unavailable",18);
        else respond(fd,200,"application/json; charset=utf-8","Content-Disposition: attachment; filename=\"Caramelo-diagnostico-b" PS4DM_REPORT_BUILD ".json\"\r\n",b.buf,b.len);
        jb_free(&b);
    } else if (!strcmp(target, "/api/log")) {
        send_log(fd, query);
    } else if (!strncmp(target, "/api/downloads", 14) && (target[14] == 0 || target[14] == '/')) {
        api_downloads(fd, method, target[14] ? target + 15 : "", body);
    } else if (!strcmp(target, "/api/history")) {
        jb_t b;
        jb_init(&b);
        history_json(&b);
        respond_json(fd, 200, &b);
        jb_free(&b);
    } else if (!strncmp(target, "/api/history/", 13) && !strcmp(method, "DELETE")) {
        respond_result(fd, history_remove(atoi(target + 13)), "no such record");
    } else if (!strncmp(target, "/api/fs/", 8)) {
        api_fs(fd, method, target + 8, query, body);
    } else if (!strcmp(target,"/api/download-destinations") && !strcmp(method,"GET")) {
        download_destinations(fd);
    } else if (!strcmp(target,"/api/download-data") && !strcmp(method,"GET")) {
        send_queue_data(fd,query);
    } else if ((!strcmp(target,"/api/install/status") && !strcmp(method,"GET")) || (!strcmp(target,"/api/install/probe") && !strcmp(method,"POST"))) {
        if(!strcmp(method,"POST"))install_probe_run();
        jb_t b;jb_init(&b);install_probe_json(&b);respond_json(fd,200,&b);jb_free(&b);
    } else if (!strcmp(target,"/api/install/task") && !strcmp(method,"GET")) {
        jb_t b;jb_init(&b);installer_json(&b);respond_json(fd,200,&b);jb_free(&b);
    } else if (!strcmp(target,"/api/install/prepare") && !strcmp(method,"POST")) {
        char err[192]="";jb_t b;jb_init(&b);int ok=installer_prepare((int)json_num(body,"download_id",0),&b,err,sizeof(err));
        if(ok)respond_json(fd,200,&b);else respond_result(fd,0,err);jb_free(&b);
    } else if (!strcmp(target,"/api/install/confirm") && !strcmp(method,"POST")) {
        char token[64]="",err[192]="";int ok=json_str(body,"confirmation",token,sizeof(token)) && json_bool(body,"confirmed",0) && installer_confirm((int)json_num(body,"download_id",0),token,err,sizeof(err));respond_result(fd,ok,err[0]?err:"Confirme o pacote antes de instalar.");
    } else if (!strcmp(target,"/api/install/acknowledge") && !strcmp(method,"POST")) {
        int ok=json_bool(body,"checked_in_ps4",0) && installer_acknowledge();respond_result(fd,ok,"Confirme a verificacao da tarefa anterior no PS4.");
    } else if (!strcmp(target,"/api/install/discard") && !strcmp(method,"POST")) {
        char token[64]="";int ok=json_str(body,"confirmation",token,sizeof(token)) && installer_discard(token);respond_result(fd,ok,"Confirmacao nao esta pendente.");
    } else if (!strcmp(target,"/api/install/cancel") && !strcmp(method,"POST")) {
        char err[192]="";int ok=installer_cancel(err,sizeof(err));respond_result(fd,ok,err);
    } else if (!strcmp(target, "/api/storage") && !strcmp(method, "GET")) {
        jb_t b; jb_init(&b); drives_json(&b); respond_json(fd, 200, &b); jb_free(&b);
    } else if (!strcmp(target, "/api/storage/verify") && !strcmp(method, "POST")) {
        char id[16]="", err[192]="";
        int ok=json_str(body,"id",id,sizeof(id)) && drives_verify(id,err,sizeof(err));
        respond_result(fd,ok,err[0]?err:"Escolha ext0 ou ext1.");
    } else if (!strcmp(target,"/api/storage/download-test") && !strcmp(method,"POST")) {
        char id[16]="",url[HTTP_URL_MAX]="",error[192]="";
        int parsed=json_str(body,"id",id,sizeof(id)) && json_str(body,"url",url,sizeof(url));
        int index=!strcmp(id,"ext0")?0:!strcmp(id,"ext1")?1:-1;
        int ok=parsed && index>=0 && drive_runtime_start((unsigned)index,url,error,sizeof(error));
        respond_result(fd,ok,error[0]?error:"Informe HD e URL validos.");
    } else if (!strcmp(target,"/api/storage/download-test/data") && !strcmp(method,"GET")) {
        send_runtime_data(fd,query);
    } else if (!strcmp(target, "/api/catalog") && !strcmp(method, "GET")) {
        jb_t b; jb_init(&b); catalog_json(&b); respond_json(fd,200,&b); jb_free(&b);
    } else if (!strcmp(target, "/api/catalog") && !strcmp(method, "POST")) {
        char err[192]=""; int ok=catalog_import(body,err,sizeof(err)); respond_result(fd,ok,err);
    } else if (!strcmp(target, "/api/settings") && !strcmp(method, "POST")) {
        int ok = json_get(body, "limit") != NULL;
        if (ok) settings_set_limit(json_num(body, "limit", 0));
        respond_result(fd, ok, "limit is required");
    } else if (!strcmp(target, "/api/favorites") && !strcmp(method, "POST")) {
        char path[FS_PATH_MAX], err[192] = "";
        int ok = json_str(body, "path", path, sizeof(path)) && settings_favorite(path, json_bool(body, "on", 1), err, sizeof(err));
        respond_result(fd, ok, err[0] ? err : "path is required");
    } else if (!strcmp(target, "/api/exit") && !strcmp(method, "POST")) {
        if(installer_busy())respond_result(fd,0,"Instalacao em andamento; aguarde ou cancele antes de encerrar.");
        else {g_web.exit_asked = 1;respond_result(fd, 1, NULL);}
    } else {
        respond(fd, 404, "text/plain", NULL, "not found", 9);
    }
    free(body);
}

static int open_listener(int quiet)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in sin;
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
#ifdef PS4DM_ORBIS
    sin.sin_len = sizeof(sin);
#endif
    sin.sin_port = htons((uint16_t)g_web.port);
    sin.sin_addr.s_addr = htonl(INADDR_ANY);
    int bound = 0;
    for (int tries = 0; tries < 20 && !bound; tries++) {
        bound = bind(fd, (struct sockaddr *)&sin, sizeof(sin)) == 0;
        if (!bound) usleep(250000);  /* a copy being replaced still holds the port */
    }
    if (!bound || listen(fd, 16) != 0) {
        if (!quiet) log_line("web: cannot listen on port %d (%s)", g_web.port, strerror(errno));
        close(fd);
        return -1;
    }
    return fd;
}

static void *server(void *arg)
{
    (void)arg;
    while (g_web.running) {
        struct pollfd p = { g_web.fd, POLLIN, 0 };
        int r = poll(&p, 1, 500);
        if (r == 0) continue;
        int c = r > 0 ? accept(g_web.fd, NULL, NULL) : -1;
        if (c < 0) {
            if (errno == EINTR || errno == EAGAIN) continue;
            /* Rest mode closes the payload's sockets: OmniPad's dashboard stayed refused after the
             * console woke until the socket was opened again (PS5, 27 Oct) */
            log_line("web: listening socket lost (%s), reopening", strerror(errno));
            close(g_web.fd);
            g_web.fd = -1;
            while (g_web.running && g_web.fd < 0) {
                sleep_ms(1000);
                g_web.fd = open_listener(1);
            }
            if (g_web.fd >= 0) log_line("web: listening again on port %d", g_web.port);
            continue;
        }
        handle(c);
        close(c);
    }
    return NULL;
}

int web_init(int port, const char *log_path)
{
    g_web.port = port;
    snprintf(g_web.log_path, sizeof(g_web.log_path), "%s", log_path);
    g_web.fd = open_listener(0);
    if (g_web.fd < 0) return 0;
    g_web.started = now_ms();
    g_web.running = 1;
    if (!thread_start(&g_web.thread, server, NULL, "web")) {
        g_web.running = 0;
        close(g_web.fd);
        return 0;
    }
    log_line("web: page on port %d", port);
    return 1;
}

int web_exit_requested(void)
{
    return g_web.exit_asked;
}

void web_cleanup(void)
{
    if (!g_web.running) return;
    g_web.running = 0;
    pthread_join(g_web.thread, NULL);
    if (g_web.fd >= 0) close(g_web.fd);
    g_web.fd = -1;
}
