#include "pkg_http.h"
#include "util.h"
#include "log.h"
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <poll.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>
static struct {int fd,running,count;pthread_t workers[4];dl_pkg_source_t *source;uint64_t size;char origin[80];} server={.fd=-1};
static int number(const char **p,uint64_t *n)
{
 const char *s=*p;*n=0;if(*s<'0'||*s>'9')return 0;
 while(*s>='0'&&*s<='9'){unsigned digit=(unsigned)(*s++-'0');if(*n>(UINT64_MAX-digit)/10)return 0;*n=*n*10+digit;}
 *p=s;return 1;
}
int pkg_http_range(const char *value,uint64_t size,uint64_t *start,uint64_t *end)
{
 *start=0;*end=size?size-1:0;if(!value || !*value)return 0;
 if(!size || strncmp(value,"bytes=",6))return -1;
 const char *p=value+6;uint64_t a,b;
 if(*p=='-'){p++;if(!number(&p,&a)||!a||*p)return -1;*start=a>=size?0:size-a;return 1;}
 if(!number(&p,&a)||*p++!='-'||a>=size)return -1;
 b=size-1;if(*p && (!number(&p,&b)||*p))return -1;
 if(b<a)return -1;
 *start=a;*end=b>=size?size-1:b;return 1;
}
static int send_all(int fd,const void *data,size_t n)
{
 const char *p=data;while(n){ssize_t w=send(fd,p,n,0);if(w<=0){if(errno==EINTR)continue;log_line("pkg-source: send failed errno=%d remaining=%zu",w<0?errno:0,n);return 0;}p+=w;n-=(size_t)w;}return 1;
}
static void simple(int fd,int code,const char *name,const char *extra)
{
 log_line("pkg-source: response status=%d",code);
 char out[512];int n=snprintf(out,sizeof(out),"HTTP/1.1 %d %s\r\nContent-Length: 0\r\nConnection: close\r\n%s\r\n",code,name,extra?extra:"");send_all(fd,out,(size_t)n);
}
/* Fixed resource only: query is irrelevant to this immutable byte source.
 * Absolute-form must name exactly our loopback origin; never follow supplied URLs. */
static int match_target(const char *target)
{
 const char *path=target;
 if(!strncasecmp(path,"http://",7)){
  size_t n=strlen(server.origin);
  if(strncasecmp(path,server.origin,n) || path[n]!='/')return 0;
  path+=n;
 }
 if(strchr(path,'#'))return 0;
 size_t n=strcspn(path,"?");return n==strlen("/package.pkg") && !strncmp(path,"/package.pkg",n);
}
static void log_target(const char *target)
{
 const char *path=target;int prefix=!strncasecmp(target,"http://",7)?7:!strncasecmp(target,"https://",8)?8:0;
 if(prefix){path=strchr(target+prefix,'/');if(!path)path="";}
 size_t n=strcspn(path,"?"),length=strlen(path);char safe[129];size_t shown=n<sizeof(safe)-1?n:sizeof(safe)-1;
 for(size_t i=0;i<shown;i++)safe[i]=(path[i]>=33 && path[i]<=126)?path[i]:'_';
 safe[shown]=0;
 log_line("pkg-source: target absolute=%d path=%s path_bytes=%zu query_bytes=%zu",prefix!=0,safe,n,length>n?length-n-1:0);
}
static void serve(int fd)
{
 /* FreeBSD accept may inherit O_NONBLOCK; Linux does not. Explicitly make each
  * accepted client blocking before its first recv, retaining bounded timeouts. */
 int flags=fcntl(fd,F_GETFL,0);
 if(flags<0){log_line("pkg-source: client get_flags failed errno=%d",errno);return;}
 if(fcntl(fd,F_SETFL,flags&~O_NONBLOCK)<0){log_line("pkg-source: client clear_nonblock failed errno=%d old_flags=0x%x",errno,flags);return;}
 int current=fcntl(fd,F_GETFL,0);
 log_line("pkg-source: accepted old_flags=0x%x new_flags=0x%x",flags,current);
 if(current<0 || (current&O_NONBLOCK)){log_line("pkg-source: client blocking verification failed errno=%d",current<0?errno:0);return;}
 struct timeval timeout={5,0};
 if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout)) || setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout))){log_line("pkg-source: client timeout setup failed errno=%d",errno);return;}
 char head[4096];size_t used=0;int complete=0;
 while(used<sizeof(head)-1){ssize_t n=recv(fd,head+used,sizeof(head)-1-used,0);if(n<=0){log_line("pkg-source: header recv=%lld errno=%d collected=%zu",(long long)n,n<0?errno:0,used);return;}used+=(size_t)n;head[used]=0;if(strstr(head,"\r\n\r\n")){complete=1;break;}}
 if(!complete){simple(fd,400,"Bad Request",NULL);return;}
 char method[8],target[2048],version[16];
 int parsed=sscanf(head,"%7s %2047s %15s",method,target,version);
 if(parsed>=2)log_target(target);
 int matched=parsed>=2 && match_target(target);
 log_line("pkg-source: request fields=%d method=%s fixed_route=%d header_bytes=%zu",parsed,parsed>=1?method:"?",matched,used);
 if(parsed!=3 || (strcmp(version,"HTTP/1.1")&&strcmp(version,"HTTP/1.0"))){simple(fd,400,"Bad Request",NULL);return;}
 if(!matched){simple(fd,404,"Not Found",NULL);return;}
 if(strcmp(method,"GET")&&strcmp(method,"HEAD")){simple(fd,405,"Method Not Allowed","Allow: GET, HEAD\r\n");return;}
 char range[160]="";int count=0;
 for(char *p=strstr(head,"\r\n");p && p[2];){p+=2;char *next=strstr(p,"\r\n");if(!next)break;if(next==p)break;
  if(!strncasecmp(p,"Range:",6)){if(++count>1){simple(fd,400,"Bad Request",NULL);return;}char *v=p+6;while(*v==' '||*v=='\t')v++;size_t len=(size_t)(next-v);while(len&&(v[len-1]==' '||v[len-1]=='\t'))len--;if(!len||len>=sizeof(range)){simple(fd,400,"Bad Request",NULL);return;}memcpy(range,v,len);range[len]=0;}
  p=next;
 }
 uint64_t start,end;int partial=pkg_http_range(range,server.size,&start,&end);
 if(partial<0){char extra[128];snprintf(extra,sizeof(extra),"Content-Range: bytes */%llu\r\n",(unsigned long long)server.size);simple(fd,416,"Range Not Satisfiable",extra);return;}
 unsigned char buffer[65536];
 int got=dl_pkg_source_read(server.source,(long long)start,buffer,1);
 if(got!=1){log_line("pkg-source: source read failed offset=%llu result=%d",(unsigned long long)start,got);simple(fd,409,"Conflict",NULL);return;}
 char response[512],content_range[140]="";
 if(partial)snprintf(content_range,sizeof(content_range),"Content-Range: bytes %llu-%llu/%llu\r\n",(unsigned long long)start,(unsigned long long)end,(unsigned long long)server.size);
 int len=snprintf(response,sizeof(response),"HTTP/1.1 %d %s\r\nContent-Type: application/octet-stream\r\nAccept-Ranges: bytes\r\nContent-Length: %llu\r\n%sCache-Control: no-store\r\nConnection: close\r\n\r\n",partial?206:200,partial?"Partial Content":"OK",(unsigned long long)(end-start+1),content_range);
 log_line("pkg-source: response status=%d start=%llu end=%llu total=%llu",partial?206:200,(unsigned long long)start,(unsigned long long)end,(unsigned long long)server.size);
 uint64_t original=start;
 if(!send_all(fd,response,(size_t)len)||!strcmp(method,"HEAD"))return;
 while(start<=end && __atomic_load_n(&server.running,__ATOMIC_ACQUIRE)){size_t want=end-start+1>sizeof(buffer)?sizeof(buffer):(size_t)(end-start+1);
  got=dl_pkg_source_read(server.source,(long long)start,buffer,want);if(got<=0 || (size_t)got>want){log_line("pkg-source: body source read failed offset=%llu result=%d",(unsigned long long)start,got);return;}if(!send_all(fd,buffer,(size_t)got))return;start+=(unsigned)got;
 }
 log_line("pkg-source: body served=%llu expected=%llu",(unsigned long long)(start-original),(unsigned long long)(end-original+1));
}
static void *worker(void *unused)
{
 (void)unused;
 while(__atomic_load_n(&server.running,__ATOMIC_ACQUIRE)){
  struct pollfd p={server.fd,POLLIN,0};if(poll(&p,1,100)<=0)continue;
  int fd=accept(server.fd,NULL,NULL);if(fd<0)continue;serve(fd);close(fd);
 }
 return NULL;
}
int pkg_http_start(dl_pkg_source_t *source,uint64_t size,char *url,size_t n)
{
 if(server.fd>=0 || !source || !size)return 0;
 int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return 0;
 struct sockaddr_in addr={0};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
#ifdef PS4DM_ORBIS
 addr.sin_len=sizeof(addr);
#endif
 socklen_t len=sizeof(addr);
 if(bind(fd,(struct sockaddr *)&addr,sizeof(addr)) || listen(fd,8) || getsockname(fd,(struct sockaddr *)&addr,&len) || fcntl(fd,F_SETFL,O_NONBLOCK)<0){log_line("pkg-source: listener setup failed errno=%d",errno);close(fd);return 0;}
 snprintf(server.origin,sizeof(server.origin),"http://127.0.0.1:%u",(unsigned)ntohs(addr.sin_port));
 server.fd=fd;server.source=source;server.size=size;__atomic_store_n(&server.running,1,__ATOMIC_RELEASE);
 for(int i=0;i<4;i++){if(!thread_start(&server.workers[i],worker,NULL,"pkg-source")){pkg_http_stop();return 0;}server.count++;}
 snprintf(url,n,"%s/package.pkg",server.origin);log_line("pkg-source: loopback listener port=%u size=%llu",(unsigned)ntohs(addr.sin_port),(unsigned long long)size);return 1;
}
void pkg_http_stop(void)
{
 __atomic_store_n(&server.running,0,__ATOMIC_RELEASE);
 for(int i=0;i<server.count;i++)pthread_join(server.workers[i],NULL);
 server.count=0;if(server.fd>=0)close(server.fd);server.fd=-1;server.source=NULL;
}
