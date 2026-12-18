/* Same translation unit exposes fixture state; unused installer flows are link-discarded. */
#include "../src/installer.c"
#include <assert.h>
static int calls,held,release_lock;
int install_backend_available(void){return 1;}
int install_probe_query_titles(const char ids[][10],int count,int *present,int *errors,int *term){assert(count==1&&!strcmp(ids[0],"PSDM00004"));calls++;present[0]=1;errors[0]=0;*term=0;return 1;}
static void *holder(void *unused){(void)unused;pthread_mutex_lock(&lock);__atomic_store_n(&held,1,__ATOMIC_RELEASE);while(!__atomic_load_n(&release_lock,__ATOMIC_ACQUIRE))usleep(1000);pthread_mutex_unlock(&lock);return NULL;}
static int query(void){const char ids[][10]={"PSDM00004"};int present[1],errors[1],term;char err[192]="";return installer_query_titles(ids,1,present,errors,&term,err,sizeof(err));}
int main(void){
 alarm(5);assert(query() && calls==1);
 int *flags[]={&job.busy,&job.thread_started,&job.registered,&job.interrupted,&test_cleanup.review,&test_cleanup.running};
 for(unsigned i=0;i<sizeof(flags)/sizeof(*flags);i++){*flags[i]=1;assert(!query() && calls==1);*flags[i]=0;}
 job.source=(dl_pkg_source_t *)1;assert(!query() && calls==1);job.source=NULL;
 pthread_t thread;assert(!pthread_create(&thread,NULL,holder,NULL));while(!__atomic_load_n(&held,__ATOMIC_ACQUIRE))usleep(1000);
 assert(!query() && calls==1);__atomic_store_n(&release_lock,1,__ATOMIC_RELEASE);assert(!pthread_join(thread,NULL));
 assert(query() && calls==2);puts("installer registry guard: pending/busy/review/interrupted/source and contended-lock refusal, no service call on refusal passed");return 0;
}
