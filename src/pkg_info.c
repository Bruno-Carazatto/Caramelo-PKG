#include "pkg_info.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SFO_MAX (256*1024)
static uint32_t be32(const unsigned char *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static uint64_t be64(const unsigned char *p){return ((uint64_t)be32(p)<<32)|be32(p+4);}
static uint16_t le16(const unsigned char *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t le32(const unsigned char *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int bounds(uint64_t off,uint64_t len,uint64_t total){return off<=total && len<=total-off;}
static int exact(pkg_read_fn read,void *ctx,uint64_t off,void *buf,size_t n,uint64_t total)
{
    if(!bounds(off,n,total))return 0;
    unsigned char *p=buf;
    while(n){size_t want=n>65536?65536:n;int got=read(ctx,(long long)off,p,want);if(got<=0 || (size_t)got>want)return 0;off+=(unsigned)got;p+=got;n-=(unsigned)got;}
    return 1;
}
static int fail(char *err,size_t n,const char *text){snprintf(err,n,"%s",text);return 0;}
static int alnum_upper(unsigned char c){return (c>='A'&&c<='Z')||(c>='0'&&c<='9');}
static int cid_ok(const unsigned char *p)
{
    for(int i=0;i<36;i++) {
        if(i==6 || i==19){if(p[i]!='-')return 0;}
        else if(i==16){if(p[i]!='_')return 0;}
        else if(i<2 || (i>=7&&i<11)){if(p[i]<'A'||p[i]>'Z')return 0;}
        else if((i>=2&&i<6)||(i>=11&&i<16)||(i>=17&&i<19)){if(p[i]<'0'||p[i]>'9')return 0;}
        else if(!alnum_upper(p[i]) && p[i]!='_')return 0;
    }
    return 1;
}
static int utf8(const unsigned char *p,size_t n)
{
    for(size_t i=0;i<n;) {
        uint32_t c=p[i++];if(c<128){if(c<32 || c==127)return 0;continue;}
        int k;uint32_t min;
        if(c>=0xc2&&c<=0xdf){c&=31;k=1;min=0x80;}
        else if(c>=0xe0&&c<=0xef){c&=15;k=2;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){c&=7;k=3;min=0x10000;}
        else return 0;
        if((size_t)k>n-i)return 0;
        while(k--){unsigned x=p[i++];if((x&0xc0)!=0x80)return 0;c=(c<<6)|(x&63);}
        if(c<min || c>0x10ffff || (c>=0xd800&&c<=0xdfff))return 0;
    }
    return 1;
}
static int text_field(const unsigned char *p,size_t len,char *out,size_t n)
{
    const unsigned char *end=memchr(p,0,len);
    if(!end || (size_t)(end-p)>=n || !utf8(p,(size_t)(end-p)))return 0;
    memcpy(out,p,(size_t)(end-p));out[end-p]=0;return 1;
}
static int sfo_parse(const unsigned char *s,size_t len,pkg_info_t *info)
{
    if(len<20 || memcmp(s,"\0PSF",4) || le32(s+4)!=0x101)return 0;
    uint32_t keys=le32(s+8),data=le32(s+12),count=le32(s+16);unsigned seen=0;
    if(!count || count>256 || keys<20+count*16 || keys>data || data>len)return 0;
    const char *names[]={"TITLE","TITLE_ID","CONTENT_ID","APP_VER","CATEGORY","SYSTEM_VER"};
    for(uint32_t i=0;i<count;i++) {
        const unsigned char *entry=s+20+i*16;uint32_t key=keys+le16(entry),n=le32(entry+4),cap=le32(entry+8),off=le32(entry+12);
        if(key<keys || key>=data || !memchr(s+key,0,data-key) || n>cap || !bounds(off,cap,len-data))return 0;
        for(unsigned k=0;k<6;k++)if(!strcmp((const char *)s+key,names[k])) {
            if(seen&(1u<<k))return 0;
            seen|=1u<<k;
            const unsigned char *v=s+data+off;
            if(k==5){if(le16(entry+2)!=0x404 || n!=4)return 0;info->system_version=le32(v);}
            else {
                if(le16(entry+2)!=0x204)return 0;
                char content[37];char *out=k==0?info->title:k==1?info->title_id:k==2?content:k==3?info->app_version:info->category;
                size_t size=k==0?sizeof(info->title):k==1?sizeof(info->title_id):k==2?sizeof(content):k==3?sizeof(info->app_version):sizeof(info->category);
                if(!text_field(v,n,out,size))return 0;
                if(k==2 && strcmp(content,info->content_id))return 0;
            }
        }
    }
    if((seen&0x1b)!=0x1b || !info->title[0] || strlen(info->title_id)!=9 || strncmp(info->title_id,info->content_id+7,9))return 0;
    size_t version_len=strlen(info->app_version);
    if(version_len<4 || version_len>5 || info->app_version[version_len-3]!='.')return 0;
    for(size_t i=0;i<version_len;i++)if(i!=version_len-3 && (info->app_version[i]<'0'||info->app_version[i]>'9'))return 0;
    return 1;
}
int pkg_inspect(pkg_read_fn reader,void *ctx,long long file_size,pkg_info_t *info,char *err,size_t n)
{
    memset(info,0,sizeof(*info));unsigned char header[0x2000];
    if(!reader || file_size<(long long)sizeof(header) || !exact(reader,ctx,0,header,sizeof(header),(uint64_t)file_size))return fail(err,n,"Arquivo pequeno ou leitura do PKG indisponivel.");
    if(memcmp(header,"\x7f" "CNT",4))return fail(err,n,"O arquivo nao tem cabecalho PKG PS4.");
    if(!cid_ok(header+0x40))return fail(err,n,"Content ID do PKG invalido.");
    memcpy(info->content_id,header+0x40,36);info->content_id[36]=0;
    info->size=be64(header+0x430);info->content_type=be32(header+0x74);info->content_flags=be32(header+0x78);
    if(!strncmp(info->content_id+7,"PPSA",4) || (info->content_type!=0x1a && info->content_type!=0x1b && info->content_type!=0x1c && info->content_type!=0x1e))return fail(err,n,"Tipo de pacote fora desta inspecao PS4.");
    if(info->size!=(uint64_t)file_size)return fail(err,n,"Tamanho real difere do tamanho declarado pelo PKG.");
    uint32_t count=be32(header+0x10),offset=be32(header+0x18);
    if(!count || count>4096 || offset<sizeof(header) || !bounds(offset,(uint64_t)count*32,info->size))return fail(err,n,"Tabela de entradas do PKG invalida.");
    uint64_t sfo_offset=0,sfo_size=0;unsigned found=0;unsigned char entry[32];
    for(uint32_t i=0;i<count;i++) {
        if(!exact(reader,ctx,(uint64_t)offset+i*32,entry,sizeof(entry),info->size))return fail(err,n,"Falha ao ler tabela do PKG.");
        if(be32(entry)==0x1000){sfo_offset=be32(entry+16);sfo_size=be32(entry+20);found++;}
    }
    if(found!=1 || sfo_size<20 || sfo_size>SFO_MAX || sfo_offset<(uint64_t)offset+count*32 || !bounds(sfo_offset,sfo_size,info->size))return fail(err,n,"PARAM.SFO ausente, duplicado ou fora dos limites.");
    unsigned char *sfo=malloc((size_t)sfo_size);if(!sfo)return fail(err,n,"Sem memoria para analisar PKG.");
    int ok=exact(reader,ctx,sfo_offset,sfo,(size_t)sfo_size,info->size) && sfo_parse(sfo,(size_t)sfo_size,info);free(sfo);
    if(!ok)return fail(err,n,"PARAM.SFO invalido ou identidade inconsistente.");
    info->is_patch=!strcmp(info->category,"gp") || !!(info->content_flags&0x60100000u);
    info->is_self=!strcmp(info->title_id,"PSDM00004");return 1;
}
void pkg_info_json(const pkg_info_t *p,jb_t *b)
{
    jb_printf(b,"{\"structure_valid\":true,\"validation_scope\":\"header_and_PARAM_SFO\",\"signature_checked\":false,\"inspection_only\":true,\"install_available\":false,\"title\":");jb_str(b,p->title);
    jb_printf(b,",\"title_id\":");jb_str(b,p->title_id);jb_printf(b,",\"content_id\":");jb_str(b,p->content_id);
    jb_printf(b,",\"app_version\":");jb_str(b,p->app_version);jb_printf(b,",\"category\":");jb_str(b,p->category);
    jb_printf(b,",\"size\":%llu,\"content_type\":%u,\"content_flags\":%u,\"system_version_hex\":\"0x%08x\",\"is_patch\":%s,\"is_self\":%s}",
              (unsigned long long)p->size,p->content_type,p->content_flags,p->system_version,p->is_patch?"true":"false",p->is_self?"true":"false");
}
