#include "drives.h"
#include "log.h"
#include "path.h"
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_DRIVE_VIEW)
#include "permissions.h"
#endif
#include "util.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#ifdef PS4DM_ORBIS
#include "Syscall.h"
#include <stddef.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
_Static_assert(offsetof(struct statfs, f_bsize) == 16 && offsetof(struct statfs, f_blocks) == 32 &&
                   offsetof(struct statfs, f_bavail) == 48,
               "Orbis filesystem counters ABI");
#endif

static char roots[DRIVES_COUNT][FS_PATH_MAX];
static const char *ids[] = {"internal", "ext0", "ext1"};
static const char *names[] = {"Armazenamento interno", "HD estendido 1", "HD estendido 2"};
static struct
{
    int state, error;
    uint64_t device, inode;
    char stage[40];
} tests[DRIVES_COUNT];
static pthread_mutex_t test_lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned sequence;
#ifdef PS4DM_TEST_DRIVES
static int fake_mount[DRIVES_COUNT];
void drives_test_configure(int i, const char *path, int mounted)
{
    snprintf(roots[i], sizeof(roots[i]), "%s", path);
    fake_mount[i] = mounted;
}
#define EVENT(s) drives_test_event(s)
#else
#define EVENT(s) ((void)0)
#endif
void drives_init(const char *internal)
{
    snprintf(roots[0], sizeof(roots[0]), "%s", internal);
    snprintf(roots[1], sizeof(roots[1]), "/mnt/ext0");
    snprintf(roots[2], sizeof(roots[2]), "/mnt/ext1");
    memset(tests, 0, sizeof(tests));
}
static int fail(drive_info_t *d, const char *stage, int error)
{
    d->error = error;
    snprintf(d->stage, sizeof(d->stage), "%s", stage);
    snprintf(d->status, sizeof(d->status), "%s",
             error == ENOENT || error == ENODEV  ? "not_connected"
             : error == EACCES || error == EPERM ? "permission_denied"
                                                 : "unavailable");
    return -1;
}
static int counters(drive_info_t *d, unsigned long long block, unsigned long long total,
                    unsigned long long free)
{
    if (!block || !total || free > total || total > (unsigned long long)LLONG_MAX / block ||
        free > (unsigned long long)LLONG_MAX / block)
        return fail(d, "counters", EINVAL);
    d->free = (long long)(block * free);
    d->total = (long long)(block * total);
    return 0;
}
/* Keep the descriptor pinned to the inspected filesystem. SDK statfs(path)
 * returns an fd, so the PS4 path exclusively uses fstatfs(fd). Mount detection
 * uses st_dev against the parent, not the SDK's unverified mount-name fields. */
static int inspect(int i, drive_info_t *d)
{
    memset(d, 0, sizeof(*d));
    d->free = d->total = -1;
    d->read_only = -1;
    snprintf(d->id, sizeof(d->id), "%s", ids[i]);
    snprintf(d->name, sizeof(d->name), "%s", names[i]);
    snprintf(d->path, sizeof(d->path), "%s", roots[i]);
    int fd = open(roots[i], O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK);
    d->path_error = fd < 0 ? errno : 0;
    int preserved = 0;
    snprintf(d->access_view, sizeof(d->access_view), "application");
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_DRIVE_VIEW)
    if (fd < 0 && i > 0)
    {
        fd = permissions_open_extended((unsigned)i - 1);
        d->view_error = fd < 0 ? errno : 0;
        preserved = fd >= 0;
        snprintf(d->access_view, sizeof(d->access_view), "%s", preserved ? "preserved_mount" : "unavailable");
        if (fd < 0)
        {
            fd = permissions_dup_extended_root((unsigned)i - 1);
            if (fd >= 0)
            {
                preserved = 1;
                snprintf(d->access_view, sizeof(d->access_view), "preserved_root");
            }
            else if (errno == ENOENT && d->path_error == ENOENT && d->view_error == EINVAL)
            {
                /* This is the granted absolute capture's observation at launch,
                 * not an inference from the sandbox ENOENT or proof of current
                 * physical disconnection after a subsequent hot-plug. */
                fail(d, "initial_lookup", ENOENT);
                snprintf(d->status, sizeof(d->status), "not_detected_at_start");
                return -1;
            }
        }
    }
#endif
    if (fd < 0)
        return fail(d, "open", i && d->view_error ? d->view_error : d->path_error);
    (void)preserved;
    d->present = 1;
    struct stat st;
    if (fstat(fd, &st) != 0)
    {
        int e = errno;
        close(fd);
        return fail(d, "metadata", e);
    }
    if (!S_ISDIR(st.st_mode))
    {
        close(fd);
        return fail(d, "type", ENOTDIR);
    }
    d->device = (uint64_t)st.st_dev;
    d->inode = (uint64_t)st.st_ino;
    if (i)
    {
        char parent[FS_PATH_MAX];
        snprintf(parent, sizeof(parent), "%s", roots[i]);
        char *slash = strrchr(parent, '/');
        if (!slash)
        {
            close(fd);
            return fail(d, "parent_path", EINVAL);
        }
        if (slash == parent)
            slash[1] = 0;
        else
            *slash = 0;
        int pfd;
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_DRIVE_VIEW)
        if (preserved)
            pfd = permissions_dup_mount_view();
        else
#endif
            pfd = open(parent, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK);
        struct stat ps;
        if (pfd < 0)
        {
            int e = errno;
            close(fd);
            return fail(d, "parent_open", e);
        }
        int r = fstat(pfd, &ps), e = errno;
        close(pfd);
        if (r != 0)
        {
            close(fd);
            return fail(d, "parent_metadata", e);
        }
        int mounted = st.st_dev != ps.st_dev;
#ifdef PS4DM_TEST_DRIVES
        mounted = fake_mount[i];
#endif
        if (!mounted)
        {
            close(fd);
            fail(d, "mount_identity", ENODEV);
            snprintf(d->status, sizeof(d->status), "mount_unverified");
            return -1;
        }
    }
    d->mounted = 1;
#ifdef PS4DM_ORBIS
    struct statfs sf = {0};
    if (fstatfs(fd, &sf) != 0)
    {
        int e = errno;
        close(fd);
        return fail(d, "fstatfs", e);
    }
    d->read_only = !!(sf.f_flags & 1u);
    int valid = counters(d, sf.f_bsize, sf.f_blocks, sf.f_bavail > 0 ? (unsigned long long)sf.f_bavail : 0);
#else
    struct statvfs sf = {0};
    if (fstatvfs(fd, &sf) != 0)
    {
        int e = errno;
        close(fd);
        return fail(d, "fstatvfs", e);
    }
    d->read_only = !!(sf.f_flag & ST_RDONLY);
    int valid = counters(d, sf.f_frsize ? sf.f_frsize : sf.f_bsize, sf.f_blocks, sf.f_bavail);
#endif
    if (valid < 0)
    {
        close(fd);
        return -1;
    }
    snprintf(d->status, sizeof(d->status), "%s", !strcmp(d->access_view, "preserved_root") ? "diagnostic_only"
                                               : d->read_only ? "read_only" : "available");
    return fd;
}
int drives_get(int i, drive_info_t *out)
{
    if (i < 0 || i >= DRIVES_COUNT)
        return 0;
    int fd = inspect(i, out);
    if (i > 0) {
        drive_boot_get((unsigned)i-1,&out->boot);
        drive_runtime_get((unsigned)i-1,&out->runtime);
    }
    if (fd >= 0)
        close(fd);
    pthread_mutex_lock(&test_lock);
    int same = (out->mounted || tests[i].state < 0) && out->device == tests[i].device &&
               out->inode == tests[i].inode &&
               (tests[i].state < 0 || strcmp(out->access_view, "preserved_root"));
    snprintf(out->test, sizeof(out->test), "%s",
             same ? (tests[i].state > 0   ? "passed"
                     : tests[i].state < 0 ? "failed"
                                          : "not_run")
                  : "not_run");
    if (same)
    {
        out->test_error = tests[i].error;
        snprintf(out->test_stage, sizeof(out->test_stage), "%s", tests[i].stage);
    }
    pthread_mutex_unlock(&test_lock);
    return 1;
}
void drives_json(jb_t *b)
{
    jb_printf(b, "{\"external_downloads_enabled\":%s,\"drives\":[",(drive_queue_ready(0)||drive_queue_ready(1))?"true":"false");
    for (int i = 0; i < DRIVES_COUNT; i++)
    {
        drive_info_t d;
        drives_get(i, &d);
        jb_printf(b, "%s{\"id\":", i ? "," : "");
        jb_str(b, d.id);
        jb_printf(b, ",\"name\":");
        jb_str(b, d.name);
        jb_printf(b, ",\"path\":");
        jb_str(b, d.path);
        if(i>0){jb_printf(b,",\"runtime\":");drive_runtime_json((unsigned)i-1,b);}
        jb_printf(b, ",\"startup_write_test\":");
        jb_str(b,!d.boot.attempted?"not_run":d.boot.passed?"passed":"failed");
        jb_printf(b, ",\"startup_test_stage\":");
        jb_str(b,d.boot.stage);
        jb_printf(b, ",\"startup_test_errno\":%d",d.boot.error);
        jb_printf(b, ",\"status\":");
        jb_str(b, d.status);
        jb_printf(b, ",\"access_view\":");
        jb_str(b, d.access_view);
        jb_printf(b, ",\"path_errno\":%d,\"view_errno\":%d", d.path_error, d.view_error);
        jb_printf(b, ",\"stage\":");
        jb_str(b, d.stage);
        jb_printf(b,
                  ",\"present\":%s,\"mounted\":%s,\"read_only\":%d,\"free\":%lld,\"total\":%lld,\"errno\":%d,"
                  "\"device\":%llu,\"write_test\":",
                  d.present ? "true" : "false", d.mounted ? "true" : "false", d.read_only, d.free, d.total,
                  d.error, (unsigned long long)d.device);
        jb_str(b, d.test);
        jb_printf(b, ",\"test_stage\":");
        jb_str(b, d.test_stage);
        jb_printf(b, ",\"test_errno\":%d}", d.test_error);
    }
    jb_printf(b, "]}");
}
static int make_at(int fd, const char *name)
{
#ifdef PS4DM_ORBIS
    /* These OpenOrbis libc functions are ENOSYS stubs on PS4. Use the named
     * filesystem syscalls from the SDK, preserving fd anchoring and errno. */
    return orbis_syscall(SYS_mkdirat, fd, name, 0700);
#else
    return mkdirat(fd, name, 0700);
#endif
}
static int remove_at(int fd, const char *name)
{
#ifdef PS4DM_ORBIS
    return orbis_syscall(SYS_unlinkat, fd, name, 0);
#else
    return unlinkat(fd, name, 0);
#endif
}
static int own_directory(int parent, const char *name, uint64_t device)
{
    if (make_at(parent, name) != 0 && errno != EEXIST)
        return -1;
    int fd = path_openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK,0,NULL);
    if (fd < 0)
        return -1;
    struct stat st;
    int result = fstat(fd, &st);
    if (result != 0 || !S_ISDIR(st.st_mode) || (uint64_t)st.st_dev != device)
    {
        int e = result != 0 ? errno : !S_ISDIR(st.st_mode) ? ENOTDIR : EXDEV;
        close(fd);
        errno = e;
        return -1;
    }
    return fd;
}
static int unchanged(int i, const drive_info_t *expected)
{
    drive_info_t current;
    int fd = inspect(i, &current);
    if (fd < 0)
        return 0;
    close(fd);
    return current.device == expected->device && current.inode == expected->inode;
}
int drives_verify(const char *id, char *error, size_t capacity)
{
    int i = id && !strcmp(id, "ext0") ? 1 : id && !strcmp(id, "ext1") ? 2 : -1;
    if (i < 0)
    {
        snprintf(error, capacity, "Escolha ext0 ou ext1.");
        return 0;
    }
    drive_runtime_info_t runtime;
    drive_runtime_get((unsigned)i-1,&runtime);
    if(runtime.ready)return drive_runtime_verify((unsigned)i-1,error,capacity);
    pthread_mutex_lock(&test_lock);
    drive_info_t d;
    int rootfd = inspect(i, &d), appfd = -1, downloadfd = -1, file = -1, created = 0, ok = 0, code = 0;
    const char *stage = "inspect";
    char filename[96] = "";
    struct stat written = {0};
    if (rootfd < 0)
    {
        code = d.error;
        stage = d.stage;
        goto done;
    }
    /* A retained root can report counters, but cannot prove a fresh mount after
     * unplug/replug. Refuse all mutation before mkdir or test-file creation. */
    if (!strcmp(d.access_view, "preserved_root"))
    {
        code = ENOTSUP;
        stage = "diagnostic_only";
        goto done;
    }
    if (d.read_only)
    {
        code = EROFS;
        stage = "read_only";
        goto done;
    }
    EVENT("opened");
    if (!unchanged(i, &d))
    {
        code = ESTALE;
        stage = "mount_changed";
        goto done;
    }
    stage = "create_ps4dm";
    appfd = own_directory(rootfd, "ps4dm", d.device);
    if (appfd < 0)
    {
        code = errno;
        goto done;
    }
    if (!unchanged(i, &d))
    {
        code = ESTALE;
        stage = "mount_changed";
        goto done;
    }
    stage = "create_downloads";
    downloadfd = own_directory(appfd, "downloads", d.device);
    if (downloadfd < 0)
    {
        code = errno;
        goto done;
    }
    if (!unchanged(i, &d))
    {
        code = ESTALE;
        stage = "mount_changed";
        goto done;
    }
    stage = "create_test";
    for (int attempt = 0; attempt < 8; attempt++)
    {
        snprintf(filename, sizeof(filename), ".caramelo-probe-%d-%lld-%u", (int)getpid(), now_ms(),
                 ++sequence);
        file = path_openat(downloadfd,filename,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_NONBLOCK,0600,NULL);
        if (file >= 0)
            break;
        if (errno != EEXIST)
            break;
    }
    if (file < 0)
    {
        code = errno;
        goto done;
    }
    created = 1;
    stage = "file_metadata";
    if (fstat(file, &written) != 0)
    {
        code = errno;
        goto done;
    }
    if (!S_ISREG(written.st_mode) || (uint64_t)written.st_dev != d.device)
    {
        code = EXDEV;
        goto done;
    }
    const char payload[] = "Caramelo PKG: teste exclusivo de armazenamento externo.\n";
    size_t used = 0;
    stage = "write";
    while (used < sizeof(payload) - 1)
    {
        ssize_t r = write(file, payload + used, sizeof(payload) - 1 - used);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0)
        {
            code = r < 0 ? errno : EIO;
            goto done;
        }
        used += (size_t)r;
    }
    stage = "sync";
    if (fsync(file) != 0)
    {
        code = errno;
        goto done;
    }
    stage = "seek";
    if (lseek(file, 0, SEEK_SET) != 0)
    {
        code = errno;
        goto done;
    }
    char received[sizeof(payload)] = {0};
    used = 0;
    stage = "read";
    while (used < sizeof(payload) - 1)
    {
        ssize_t r = read(file, received + used, sizeof(payload) - 1 - used);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0)
        {
            code = r < 0 ? errno : EIO;
            goto done;
        }
        used += (size_t)r;
    }
    stage = "compare";
    if (memcmp(payload, received, sizeof(payload) - 1))
    {
        code = EIO;
        goto done;
    }
    if (!unchanged(i, &d))
    {
        code = ESTALE;
        stage = "mount_changed";
        goto done;
    }
    ok = 1;
done:
    if (created)
    {
        int check = path_openat(downloadfd,filename,O_RDONLY|O_NOFOLLOW|O_NONBLOCK,0,NULL);
        struct stat actual;
        if (check < 0 || fstat(check, &actual) != 0 || actual.st_dev != written.st_dev ||
            actual.st_ino != written.st_ino)
        {
            ok = 0;
            code = ESTALE;
            stage = "cleanup_identity";
        }
        else if (remove_at(downloadfd, filename) != 0)
        {
            ok = 0;
            code = errno;
            stage = "cleanup";
        }
        if (check >= 0)
            close(check);
    }
    if (file >= 0 && close(file) != 0)
    {
        ok = 0;
        code = errno;
        stage = "close";
    }
    if (downloadfd >= 0)
        close(downloadfd);
    if (appfd >= 0)
        close(appfd);
    if (rootfd >= 0)
        close(rootfd);
    tests[i].state = ok ? 1 : -1;
    tests[i].error = ok ? 0 : code;
    tests[i].device = d.device;
    tests[i].inode = d.inode;
    snprintf(tests[i].stage, sizeof(tests[i].stage), "%s", ok ? "complete" : stage);
    log_line("drives: id=%s mounted=%d device=%llu free=%lld total=%lld test=%s stage=%s errno=%d", id,
             d.mounted, (unsigned long long)d.device, d.free, d.total, ok ? "passed" : "failed",
             ok ? "complete" : stage, code);
    if (!ok)
    {
        if (!strcmp(stage, "diagnostic_only"))
            snprintf(error, capacity, "HD consultado por descritor preservado; escrita durante o uso ainda nao validada.");
        else if (!strcmp(stage, "initial_lookup"))
            snprintf(error, capacity, "HD nao detectado ao abrir o aplicativo. Se acabou de conecta-lo, reabra o app.");
        else
            snprintf(error, capacity, "Verificacao do HD falhou em %s (errno %d).", stage, code);
    }
    pthread_mutex_unlock(&test_lock);
    return ok;
}
