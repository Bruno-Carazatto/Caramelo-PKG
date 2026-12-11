#include "drive_runtime.h"
#include "web.h"
#include "dl.h"
#include "drives.h"
#include "fs.h"
#include "http.h"
#include "history.h"
#include "settings.h"
#include "catalog.h"
#include "log.h"
#include "util.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
int main(int argc,char **argv)
{
    assert(argc==4);char downloads[4096],state[4096],log[4096];
    snprintf(downloads,sizeof(downloads),"%s/downloads",argv[2]);
    snprintf(state,sizeof(state),"%s/state",argv[2]);snprintf(log,sizeof(log),"%s/log.txt",argv[2]);
    assert(mkdir(downloads,0700)==0 || errno==EEXIST);assert(mkdir(state,0700)==0 || errno==EEXIST);log_init(log);assert(http_init());
    const char *roots[]={downloads};fs_set_roots(roots,1);drives_init(downloads);
    settings_init(state);catalog_init(state);history_init(state);
    char queue[8192];snprintf(queue,sizeof(queue),"%s/queue.json",state);drive_queue_recovery_path(queue);
    int fd=open(argv[3],O_RDONLY|O_DIRECTORY);struct stat st;assert(fd>=0 && fstat(fd,&st)==0);
    assert(drive_runtime_prepare(0,argv[3],fd,(uint64_t)st.st_dev));close(fd);
    assert(dl_init(state));assert(web_init(atoi(argv[1]),log));
    while(!web_exit_requested())sleep_ms(10);
    web_cleanup();dl_stop();drive_runtime_stop();fs_stop();log_close();
}
