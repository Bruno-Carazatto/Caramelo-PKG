#include "catalog.h"
#include "fs.h"
#include "log.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <fcntl.h>

static catalog_entry_t entries[CATALOG_MAX];
static int count, blocked;
static char file[FS_PATH_MAX];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static int url_ok(const char *url)
{
    size_t prefix = !strncasecmp(url, "https://", 8) ? 8 : !strncasecmp(url, "http://", 7) ? 7 : 0;
    if (!prefix || !url[prefix] || strlen(url) >= HTTP_URL_MAX)
        return 0;
    for (const unsigned char *p = (const unsigned char *)url; *p; p++)
        if (*p <= 32 || *p == 127)
            return 0;
    const char *end = url + prefix + strcspn(url + prefix, "/?#");
    return end > url + prefix && url[prefix] != ':' &&
           !memchr(url + prefix, '@', (size_t)(end - url - prefix));
}
static void body(jb_t *b, const catalog_entry_t *list, int len)
{
    jb_printf(b, "{\"items\":[");
    for (int i = 0; i < len; i++)
    {
        jb_printf(b, "%s{\"url\":", i ? "," : "");
        jb_str(b, list[i].url);
        jb_printf(b, ",\"name\":");
        jb_str(b, list[i].name);
        jb_printf(b, "}");
    }
    jb_printf(b, "]}");
}
static int append(catalog_entry_t *next, int *len, const char *url, const char *name, char *err, size_t n)
{
    if (!url_ok(url))
    {
        snprintf(err, n, "Use um link HTTP ou HTTPS sem espacos, usuario ou senha.");
        return 0;
    }
    for (int i = 0; i < *len; i++)
        if (!strcmp(next[i].url, url))
            return 1;
    if (*len == CATALOG_MAX)
    {
        snprintf(err, n, "O catalogo aceita ate %d links.", CATALOG_MAX);
        return 0;
    }
    catalog_entry_t *e = &next[(*len)++];
    snprintf(e->url, sizeof(e->url), "%s", url);
    if (name && *name)
        snprintf(e->name, sizeof(e->name), "%s", name);
    else if (!http_url_name(url, e->name, sizeof(e->name)))
        snprintf(e->name, sizeof(e->name), "PKG sem nome");
    return 1;
}
static int parse(catalog_entry_t *next, int *len, const char *input, char *err, size_t n)
{
    const char *p = json_get(input, "items"), *item;
    if (!p || *p != '[')
    {
        snprintf(err, n, "items deve ser uma lista de links.");
        return 0;
    }
    p++;
    for (;;)
    {
        while (isspace((unsigned char)*p))
            p++;
        if (*p == ']')
        {
            p++;
            break;
        }
        if (*p != '{')
        {
            snprintf(err, n, "Entrada JSON invalida.");
            return 0;
        }
        const char *after = json_next(p, &item);
        if (!after || after == p)
        {
            snprintf(err, n, "Lista JSON incompleta.");
            return 0;
        }
        catalog_entry_t e;
        char url[HTTP_URL_MAX + 1], name[CATALOG_NAME + 1];
        if (!json_str(item, "url", url, sizeof(url)) || strlen(url) >= sizeof(e.url))
        {
            snprintf(err, n, "Link ausente, invalido ou muito longo.");
            return 0;
        }
        if (!json_str(item, "name", name, sizeof(name)))
            name[0] = 0;
        if (strlen(name) >= sizeof(e.name))
        {
            snprintf(err, n, "Nome muito longo.");
            return 0;
        }
        memcpy(e.url, url, strlen(url) + 1);
        memcpy(e.name, name, strlen(name) + 1);
        if (!append(next, len, e.url, e.name, err, n))
            return 0;
        p = after;
        while (isspace((unsigned char)*p))
            p++;
        if (*p == ']')
        {
            p++;
            break;
        }
        if (*p++ != ',')
        {
            snprintf(err, n, "Separador JSON invalido.");
            return 0;
        }
        while (isspace((unsigned char)*p))
            p++;
        if (*p == ']')
        {
            snprintf(err, n, "Virgula sem entrada JSON.");
            return 0;
        }
    }
    while (isspace((unsigned char)*p))
        p++;
    if (*p++ != '}')
    {
        snprintf(err, n, "Objeto JSON incompleto.");
        return 0;
    }
    while (isspace((unsigned char)*p))
        p++;
    if (*p)
    {
        snprintf(err, n, "Dados apos o objeto JSON.");
        return 0;
    }
    return 1;
}
static int commit(catalog_entry_t *next, int len, char *err, size_t n)
{
    jb_t b;
    jb_init(&b);
    body(&b, next, len);
    char tmp[FS_PATH_MAX + 8];
    snprintf(tmp, sizeof(tmp), "%s.tmp", file);
    /* Never follow/reuse a preexisting scratch file: it may refer to user data. */
    int fd=b.failed?-1:open(tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
    int owned=fd>=0;
    FILE *f=fd>=0?fdopen(fd,"wb"):NULL;
    if(fd>=0 && !f)close(fd);
    int ok = f && fwrite(b.buf, 1, b.len, f) == b.len;
    if (f && fclose(f) != 0)
        ok = 0;
    if (ok)
        ok = rename(tmp, file) == 0;
    if (!ok)
    {
        if(owned)unlink(tmp);
        snprintf(err, n, "Nao foi possivel salvar o catalogo no console.");
    }
    else
    {
        memcpy(entries, next, (size_t)len * sizeof(*next));
        count = len;
    }
    jb_free(&b);
    return ok;
}
void catalog_init(const char *state_dir)
{
    pthread_mutex_lock(&lock);
    count = 0;
    blocked = 0;
    if (snprintf(file, sizeof(file), "%s/catalog.json", state_dir) >= (int)sizeof(file))
        blocked = 1;
    FILE *f = blocked ? NULL : fopen(file, "rb");
    if (f)
    {
        const size_t cap = 2 * 1024 * 1024;
        char *buf = malloc(cap);
        catalog_entry_t *next = calloc(CATALOG_MAX, sizeof(*next));
        char err[192] = "";
        int len = 0;
        size_t got = buf ? fread(buf, 1, cap - 1, f) : 0;
        int read_ok = buf && !ferror(f) && feof(f);
        fclose(f);
        if (buf)
            buf[got] = 0;
        if (!read_ok || !next || !parse(next, &len, buf, err, sizeof(err)))
        {
            blocked = 1;
            log_line("catalog: existing file unreadable/invalid; preserving it");
        }
        else
        {
            memcpy(entries, next, (size_t)len * sizeof(*next));
            count = len;
        }
        free(buf);
        free(next);
    }
    else if (!blocked && errno != ENOENT)
    {
        blocked = 1;
        log_line("catalog: cannot read existing file; preserving it");
    }
    pthread_mutex_unlock(&lock);
}
int catalog_count(void)
{
    pthread_mutex_lock(&lock);
    int n = count;
    pthread_mutex_unlock(&lock);
    return n;
}
int catalog_get(int index, catalog_entry_t *out)
{
    pthread_mutex_lock(&lock);
    int ok = index >= 0 && index < count;
    if (ok)
        *out = entries[index];
    pthread_mutex_unlock(&lock);
    return ok;
}
void catalog_json(jb_t *b)
{
    pthread_mutex_lock(&lock);
    body(b, entries, count);
    pthread_mutex_unlock(&lock);
}
int catalog_import(const char *input, char *err, size_t n)
{
    pthread_mutex_lock(&lock);
    int ok = 0;
    catalog_entry_t *next = malloc(sizeof(entries));
    int len = count;
    if (blocked)
        snprintf(err, n, "Catalogo existente indisponivel; consulte o log.");
    else if (!next)
        snprintf(err, n, "Sem memoria para o catalogo.");
    else
    {
        memcpy(next, entries, sizeof(entries));
        ok = parse(next, &len, input, err, n) && commit(next, len, err, n);
    }
    free(next);
    pthread_mutex_unlock(&lock);
    return ok;
}
int catalog_add(const char *url, const char *name, char *err, size_t n)
{
    jb_t b;
    jb_init(&b);
    jb_printf(&b, "{\"items\":[{\"url\":");
    jb_str(&b, url);
    jb_printf(&b, ",\"name\":");
    jb_str(&b, name);
    jb_printf(&b, "}]}");
    int ok = !b.failed && catalog_import(b.buf, err, n);
    jb_free(&b);
    return ok;
}

/* Metadata-only transaction. commit publishes memory only after rename succeeds. */
static int change_checked(const catalog_entry_t *expected, const char *name, int remove,
                          char *err, size_t n)
{
    char clean[CATALOG_NAME];
    if(!expected || strnlen(expected->url,sizeof(expected->url))==sizeof(expected->url) ||
       strnlen(expected->name,sizeof(expected->name))==sizeof(expected->name)){
        snprintf(err,n,"Fonte invalida; volte e selecione novamente.");return 0;
    }
    if(!remove){
        size_t len=name?strnlen(name,CATALOG_NAME):0;
        if(!len || len>=CATALOG_NAME){snprintf(err,n,"Use um nome entre 1 e 127 bytes.");return 0;}
        for(size_t i=0;i<len;i++)if((unsigned char)name[i]<32 || (unsigned char)name[i]==127){
            snprintf(err,n,"O nome nao pode conter caracteres de controle.");return 0;
        }
        size_t start=0;while(start<len && name[start]==' ')start++;
        while(len>start && name[len-1]==' ')len--;
        if(len==start){snprintf(err,n,"Digite um nome para a fonte.");return 0;}
        memcpy(clean,name+start,len-start);clean[len-start]=0;
    }
    pthread_mutex_lock(&lock);
    int at=-1,ok=0;
    if(blocked)snprintf(err,n,"Catalogo existente indisponivel; consulte o log.");
    else{
        for(int i=0;i<count;i++)if(!strcmp(entries[i].url,expected->url)){at=i;break;}
        if(at<0 || strcmp(entries[at].name,expected->name))
            snprintf(err,n,"A fonte mudou ou foi removida. Volte e selecione novamente.");
        else{
            catalog_entry_t *next=malloc(sizeof(entries));
            if(!next)snprintf(err,n,"Sem memoria para o catalogo.");
            else{
                memcpy(next,entries,sizeof(entries));int len=count;
                if(remove){len--;memmove(next+at,next+at+1,(size_t)(len-at)*sizeof(*next));}
                else snprintf(next[at].name,sizeof(next[at].name),"%s",clean);
                ok=commit(next,len,err,n);free(next);
            }
        }
    }
    pthread_mutex_unlock(&lock);return ok;
}
int catalog_rename_checked(const catalog_entry_t *expected,const char *name,char *err,size_t n)
{
    return change_checked(expected,name,0,err,n);
}
int catalog_remove_checked(const catalog_entry_t *expected,char *err,size_t n)
{
    return change_checked(expected,NULL,1,err,n);
}
