#include "storage.h"
#include "log.h"
#include "permissions.h"
#include "fs.h"
#include "http.h"
#include "path.h"
#include "util.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef PS4DM_ORBIS
#include <sys/syscall.h>
#include "Syscall.h"
#endif

static unsigned sequence;

/* Exclusive temporary files: never truncate an existing file. Check the same
 * create/write/read operations the downloader needs, then remove our own file. */
static int probe_file(const char *dir, const char *phase, int native)
{
    char path[4096];
    if (snprintf(path, sizeof(path), "%s/.ps4dm-io-%ld-%u", dir,
                 (long)getpid(), ++sequence) >= (int)sizeof(path)) return 0;
    int fd;
    errno = 0;
#ifdef PS4DM_ORBIS
    if (native) fd = orbis_syscall(SYS_open, path, O_RDWR | O_CREAT | O_EXCL, 0600);
    else
#endif
        fd = open(path, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        log_line("storage: %s %s path=%s create failed errno=%d", phase,
                 native ? "native" : "libc", dir, errno);
        return 0;
    }
    const char expected = 'P';
    char received = 0;
    int ok = write(fd, &expected, 1) == 1 && lseek(fd, 0, SEEK_SET) == 0 &&
             read(fd, &received, 1) == 1 && received == expected;
    int io_error = ok ? 0 : errno;
    struct stat descriptor, named;
    errno = 0;
    int descriptor_result = fstat(fd, &descriptor);
    int descriptor_error = descriptor_result ? errno : 0;
    errno = 0;
    int named_result = stat(path, &named);
    int named_error = named_result ? errno : 0;
    int sizes_ok = descriptor_result == 0 && named_result == 0 &&
                   descriptor.st_size == 1 && named.st_size == 1;
    log_line("storage: %s %s known-size=1 fstat_size=%lld errno=%d stat_size=%lld errno=%d",
             phase, native ? "native" : "libc",
             descriptor_result ? -1LL : (long long)descriptor.st_size, descriptor_error,
             named_result ? -1LL : (long long)named.st_size, named_error);
    int closed = close(fd);
    int close_error = closed ? errno : 0;
    int removed = unlink(path);
    int remove_error = removed ? errno : 0;
    log_line("storage: %s %s path=%s io=%d errno=%d close_errno=%d cleanup_errno=%d",
             phase, native ? "native" : "libc", dir, ok, io_error, close_error, remove_error);
    return ok && sizes_ok && closed == 0 && removed == 0;
}

typedef struct {
    const char *downloads, *state, *phase;
    int ok;
} probe_t;

static int probe_roots(probe_t *p)
{
    int downloads = probe_file(p->downloads, p->phase, 0);
    int state = probe_file(p->state, p->phase, 0);
#ifdef PS4DM_ORBIS
    const char *system_paths[] = { "/app0", "/common" };
    for (unsigned i = 0; i < sizeof(system_paths) / sizeof(system_paths[0]); i++) {
        struct stat system_entry;
        errno = 0;
        int result = stat(system_paths[i], &system_entry);
        log_line("storage: %s view path=%s result=%d errno=%d", p->phase,
                 system_paths[i], result, result ? errno : 0);
    }
#endif
    const char *roots[] = { p->downloads, p->state };
    for (unsigned i = 0; i < sizeof(roots) / sizeof(roots[0]); i++) {
        char resolved[4096];
        struct stat entry;
        errno = 0;
        int fd = open(roots[i], O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
        int open_error = fd < 0 ? errno : 0;
        errno = 0;
        int result = fd < 0 ? -1 : fstat(fd, &entry);
        int metadata_error = fd < 0 ? open_error : result ? errno : 0;
        if (fd >= 0) close(fd);
        log_line("storage: %s metadata path=%s open_errno=%d fstat_result=%d errno=%d",
                 p->phase, roots[i], open_error, result, metadata_error);
        errno = 0;
        int ok = path_real(roots[i], resolved, sizeof(resolved)) != NULL;
        log_line("storage: %s resolve path=%s ok=%d errno=%d", p->phase, roots[i], ok, ok ? 0 : errno);
    }
#ifdef PS4DM_ORBIS
    /* Diagnostic comparison only. A native success does not hide a libc failure. */
    probe_file(p->downloads, p->phase, 1);
    probe_file(p->state, p->phase, 1);
    log_line("storage: %s uid=%d euid=%d", p->phase,
             orbis_syscall(SYS_getuid), orbis_syscall(SYS_geteuid));
#endif
    return downloads && state;
}

static void *probe_worker(void *arg)
{
    probe_t *p = arg;
    p->ok = probe_roots(p);
    return NULL;
}

static int probe_contexts(const char *downloads, const char *state, const char *phase)
{
    probe_t p = { downloads, state, phase, 0 };
    int main_ok = probe_roots(&p);
    pthread_t worker;
    if (!thread_start(&worker, probe_worker, &p, "storage-check")) return 0;
    if (pthread_join(worker, NULL) != 0) return 0;
    return main_ok && p.ok;
}

int storage_prepare(const char *downloads, const char *state)
{
    int before = probe_contexts(downloads, state, "before permissions");
    int permission_status=permissions_init();
    if (permission_status<0) return -1;
    if (!permission_status) {
        log_line("storage: continuing with original permissions; writable=%d", before);
        return before;
    }
    int after = probe_contexts(downloads, state, "after permissions");
    log_line("storage: baseline write access before=%d granted=%d", before, after);
    for (unsigned profile = 0; profile < PERMISSIONS_PROFILE_COUNT; profile++) {
        if (!permissions_select_profile(profile)) break;
        char phase[64];
        snprintf(phase, sizeof(phase), "application profile %u", profile);
        int writable = probe_contexts(downloads, state, phase);
        long long free_bytes = fs_free_bytes(downloads);
        int trusted_roots = http_trust_count();
        log_line("storage: profile %u write=%d free=%lld CA_count=%d", profile, writable, free_bytes, trusted_roots);
        if (writable && free_bytes >= 0 && trusted_roots > 0) {
            log_line("storage: application profile %u selected after all local checks passed", profile);
            return 1;
        }
    }
    log_line("storage: no complete application profile; restoring original credentials before workers start");
    if (!permissions_stop()) {
        log_line("storage: credential restore refused; write access remains unverified");
        return 0;
    }
    return probe_contexts(downloads, state, "after restore");
}
