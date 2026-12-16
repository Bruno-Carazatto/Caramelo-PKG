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
#include <stdint.h>

static catalog_entry_t entries[CATALOG_MAX];
static int count, blocked;
static uint64_t revision;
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
static int parse_counted(catalog_entry_t *next, int *len, const char *input, int *seen, char *err, size_t n)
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
        if (!json_str(item, "name", name, sizeof(name))){
            if(seen && json_get(item,"name")){snprintf(err,n,"O nome da fonte deve ser texto.");return 0;}
            name[0] = 0;
        }
        if (strlen(name) >= sizeof(e.name))
        {
            snprintf(err, n, "Nome muito longo.");
            return 0;
        }
        memcpy(e.url, url, strlen(url) + 1);
        memcpy(e.name, name, strlen(name) + 1);
        if(seen)for(const unsigned char *c=(const unsigned char *)e.name;*c;c++)
            if(*c<32 || *c==127){snprintf(err,n,"Nome da lista contem caracteres de controle.");return 0;}
        if (!append(next, len, e.url, e.name, err, n))
            return 0;
        if(seen)(*seen)++;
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
static int parse(catalog_entry_t *next,int *len,const char *input,char *err,size_t n)
{
    return parse_counted(next,len,input,NULL,err,n);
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
        revision++;
    }
    jb_free(&b);
    return ok;
}
void catalog_init(const char *state_dir)
{
    pthread_mutex_lock(&lock);
    count = 0;
    blocked = 0;
    revision++;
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
static int change_checked(const catalog_entry_t *expected, const char *name, int operation,
                          char *err, size_t n)
{
    char clean[CATALOG_NAME];
    if(!expected || strnlen(expected->url,sizeof(expected->url))==sizeof(expected->url) ||
       strnlen(expected->name,sizeof(expected->name))==sizeof(expected->name)){
        snprintf(err,n,"Fonte invalida; volte e selecione novamente.");return 0;
    }
    if(operation==2 && (!name || !url_ok(name))){snprintf(err,n,"Use um link HTTP ou HTTPS sem espacos, usuario ou senha.");return 0;}
    if(operation==0){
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
        else if(operation==2 && !strcmp(entries[at].url,name))ok=1;
        else{
            int duplicate=0;
            if(operation==2)for(int i=0;i<count;i++)if(i!=at && !strcmp(entries[i].url,name))duplicate=1;
            if(duplicate){snprintf(err,n,"Esse link ja pertence a outra fonte. Nenhuma fonte foi alterada.");pthread_mutex_unlock(&lock);return 0;}
            catalog_entry_t *next=malloc(sizeof(entries));
            if(!next)snprintf(err,n,"Sem memoria para o catalogo.");
            else{
                memcpy(next,entries,sizeof(entries));int len=count;
                if(operation==1){len--;memmove(next+at,next+at+1,(size_t)(len-at)*sizeof(*next));}
                else if(operation==2)snprintf(next[at].url,sizeof(next[at].url),"%s",name);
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

int catalog_relink_checked(const catalog_entry_t *expected,const char *url,char *err,size_t n)
{
    return change_checked(expected,url,2,err,n);
}

/* Strict bounded JSON for untrusted list documents; C strings cannot represent NUL. */
static const unsigned char *list_ws(const unsigned char *p)
{
    while(*p==' ' || *p=='\t' || *p=='\r' || *p=='\n')p++;
    return p;
}
static int list_hex4(const unsigned char **cursor,unsigned *out)
{
    const unsigned char *p=*cursor;unsigned v=0;
    for(int i=0;i<4;i++){
        unsigned c=*p++,h;
        if(c>='0' && c<='9')h=c-'0';
        else if(c>='a' && c<='f')h=c-'a'+10;
        else if(c>='A' && c<='F')h=c-'A'+10;
        else return 0;
        v=(v<<4)|h;
    }
    *cursor=p;*out=v;return 1;
}
static const unsigned char *list_string(const unsigned char *p)
{
    if(*p++!='"')return NULL;
    while(*p && *p!='"'){
        unsigned c=*p++;
        if(c<32)return NULL;
        if(c=='\\'){
            c=*p++;if(!c)return NULL;
            if(c=='u'){
                unsigned cp;if(!list_hex4(&p,&cp) || !cp)return NULL;
                if(cp>=0xd800 && cp<=0xdbff){
                    if(p[0]!='\\' || p[1]!='u')return NULL;
                    p+=2;unsigned low;if(!list_hex4(&p,&low) || low<0xdc00 || low>0xdfff)return NULL;
                }else if(cp>=0xdc00 && cp<=0xdfff)return NULL;
            }else if(!strchr("\"\\/bfnrt",(int)c))return NULL;
        }else if(c>=128){
            int extra;unsigned cp,min;
            if(c>=0xc2 && c<=0xdf){extra=1;cp=c&31;min=0x80;}
            else if(c>=0xe0 && c<=0xef){extra=2;cp=c&15;min=0x800;}
            else if(c>=0xf0 && c<=0xf4){extra=3;cp=c&7;min=0x10000;}
            else return NULL;
            for(int i=0;i<extra;i++){unsigned tail=*p++;if((tail&0xc0)!=0x80)return NULL;cp=(cp<<6)|(tail&63);}
            if(cp<min || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff))return NULL;
        }
    }
    return *p=='"'?p+1:NULL;
}
static const unsigned char *list_value(const unsigned char *p,int depth)
{
    if(depth>64)return NULL;
    p=list_ws(p);
    if(*p=='"')return list_string(p);
    if(*p=='{' || *p=='['){
        int object=*p=='{';unsigned close=object?'}':']';p=list_ws(p+1);
        if(*p==close)return p+1;
        for(;;){
            if(object){p=list_string(p);if(!p)return NULL;p=list_ws(p);if(*p++!=':')return NULL;}
            p=list_value(p,depth+1);if(!p)return NULL;p=list_ws(p);
            if(*p==close)return p+1;
            if(*p++!=',')return NULL;
            p=list_ws(p);
        }
    }
    if(!strncmp((const char *)p,"true",4))return p+4;
    if(!strncmp((const char *)p,"false",5))return p+5;
    if(!strncmp((const char *)p,"null",4))return p+4;
    if(*p=='-')p++;
    if(*p=='0')p++;
    else{if(*p<'1' || *p>'9')return NULL;while(*p>='0' && *p<='9')p++;}
    if(*p=='.'){p++;if(*p<'0' || *p>'9')return NULL;while(*p>='0' && *p<='9')p++;}
    if(*p=='e' || *p=='E'){p++;if(*p=='+' || *p=='-')p++;if(*p<'0' || *p>'9')return NULL;while(*p>='0' && *p<='9')p++;}
    return p;
}
static int list_document_valid(const char *input)
{
    if(!input)return 0;
    const unsigned char *end=list_value((const unsigned char *)input,0);
    return end && !*list_ws(end);
}

struct catalog_import_plan {
    catalog_entry_t entries[CATALOG_MAX];
    uint64_t revision;
    int base, count, seen, consumed;
};
int catalog_url_valid(const char *url){return url && url_ok(url);}
catalog_import_plan_t *catalog_import_preview(const char *input,char *err,size_t n)
{
    if(!list_document_valid(input)){snprintf(err,n,"JSON invalido, profundo demais ou com texto nao suportado.");return NULL;}
    catalog_import_plan_t *p=calloc(1,sizeof(*p));
    catalog_entry_t *incoming=calloc(CATALOG_MAX,sizeof(*incoming));
    if(!p || !incoming){snprintf(err,n,"Sem memoria para analisar a lista.");free(p);free(incoming);return NULL;}
    int len=0,seen=0;
    int ok=input && parse_counted(incoming,&len,input,&seen,err,n);
    if(ok)for(int i=0;ok && i<len;i++)for(const unsigned char *c=(const unsigned char *)incoming[i].name;*c;c++)
        if(*c<32 || *c==127){snprintf(err,n,"Nome da lista contem caracteres de controle.");ok=0;break;}
    if(ok && (seen<1 || seen>CATALOG_MAX)){snprintf(err,n,"A lista deve conter entre 1 e 200 entradas.");ok=0;}
    if(ok){
        pthread_mutex_lock(&lock);
        if(blocked){snprintf(err,n,"Catalogo existente indisponivel; consulte o log.");ok=0;}
        else{
            memcpy(p->entries,entries,sizeof(entries));p->base=p->count=count;p->revision=revision;p->seen=seen;
            for(int i=0;ok && i<len;i++)ok=append(p->entries,&p->count,incoming[i].url,incoming[i].name,err,n);
        }
        pthread_mutex_unlock(&lock);
    }
    free(incoming);if(!ok){free(p);return NULL;}return p;
}
void catalog_import_plan_free(catalog_import_plan_t *p){free(p);}
void catalog_import_plan_counts(const catalog_import_plan_t *p,int *added,int *duplicates,int *total)
{
    *added=p?p->count-p->base:0;*duplicates=p?p->seen-(p->count-p->base):0;*total=p?p->count:0;
}
int catalog_import_plan_entry(const catalog_import_plan_t *p,int i,catalog_entry_t *out)
{
    if(!p || i<0 || i>=p->count-p->base)return 0;
    *out=p->entries[p->base+i];return 1;
}
int catalog_import_plan_commit(catalog_import_plan_t *p,char *err,size_t n)
{
    pthread_mutex_lock(&lock);int ok=0;
    if(!p || p->consumed)snprintf(err,n,"Previa expirada; consulte a lista novamente.");
    else if(blocked || p->revision!=revision){snprintf(err,n,"O catalogo mudou. Consulte e revise a lista novamente.");p->consumed=1;}
    else{p->consumed=1;ok=p->count==p->base?1:commit(p->entries,p->count,err,n);}
    pthread_mutex_unlock(&lock);return ok;
}
