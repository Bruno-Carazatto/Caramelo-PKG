#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H
#include "json.h"
#define DIAGNOSTIC_VOLUMES 3
typedef struct {
    int available,present,mounted,read_only,error,write_error;
    int startup_attempted,startup_passed,startup_error,runtime_ready,runtime_verified;
    long long free,total;
    char status[32],write_test[24];
} diagnostic_volume_t;
typedef struct {
    int sources,queue_available,total,done,paused,failed,active,other,pending_delete;
    int cert_errors,page_errors,insecure_tasks;
    int native_available,video_error,pad_error,installer_available,installer_busy;
    char installer_state[24],installer_error[16];
    diagnostic_volume_t volumes[DIAGNOSTIC_VOLUMES];
} diagnostic_t;
/* Read-only snapshots. No names, URLs, paths, raw errors/logs or network requests. */
int diagnostics_collect(diagnostic_t *out);
void diagnostics_json(const diagnostic_t *snapshot,jb_t *out);
#endif
