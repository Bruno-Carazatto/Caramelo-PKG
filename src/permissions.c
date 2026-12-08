#include "permissions.h"
#include "log.h"
#include "path.h"

#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_GOLDHEN)
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "GoldHEN.h"
#include "Syscall.h"

_Static_assert(sizeof(struct jailbreak_backup) == 72, "GoldHEN backup ABI changed");

static struct jailbreak_backup saved_credentials, elevated_credentials;
static int active, elevated_saved, selected_profile = -1;
static int application_root = -1;
static int mount_view = -1, mount_view_error = ENXIO;

/* Captured before restoring the application namespace. These handles are
 * read-only diagnostic references, never authorization for external writes. */
static int extended_roots[2] = {-1, -1};
static int extended_errors[2] = {ENXIO, ENXIO};

static int checked_directory(const char *path)
{
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return -1;
    struct stat st;
    int result = fstat(fd, &st);
    if (result != 0 || !S_ISDIR(st.st_mode))
    {
        int e = result != 0 ? errno : ENOTDIR;
        close(fd);
        errno = e;
        return -1;
    }
    return fd;
}

static void preserve_extended_roots(void)
{
    /* Compare absolute and relative lookup on an existing internal directory.
     * Failure of openat on ext0 alone does not distinguish namespace restrictions
     * from a generally incompatible relative lookup operation. No writes here. */
    int parent = checked_directory("/data/ps4dm");
    int parent_error = parent < 0 ? errno : 0;
    int direct = checked_directory("/data/ps4dm/downloads");
    int direct_error = direct < 0 ? errno : 0;
    int compatibility_error = 0;
    int relative = parent < 0 ? -1 : path_openat(parent, "downloads", O_RDONLY | O_DIRECTORY, 0,
                                                &compatibility_error);
    int relative_error = parent < 0 ? parent_error : relative < 0 ? errno : 0;
    log_line("permissions: internal lookup control parent_errno=%d absolute_errno=%d relative_errno=%d compatibility_errno=%d",
             parent_error, direct_error, relative_error, compatibility_error);
    if (relative >= 0) close(relative);
    if (direct >= 0) close(direct);
    if (parent >= 0) close(parent);
    for (unsigned i = 0; i < 2; i++)
    {
        extended_roots[i] = checked_directory(i ? "/mnt/ext1" : "/mnt/ext0");
        extended_errors[i] = extended_roots[i] < 0 ? errno : 0;
        log_line("permissions: granted absolute ext%u read-only capture fd=%d errno=%d",
                 i, extended_roots[i], extended_errors[i]);
    }
}
int permissions_dup_extended_root(unsigned index)
{
    if (index > 1)
    {
        errno = EINVAL;
        return -1;
    }
    if (extended_roots[index] < 0)
    {
        errno = extended_errors[index];
        return -1;
    }
    return dup(extended_roots[index]);
}

static void preserve_mount_view(void)
{
    int fd = open("/mnt", O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    int e = fd < 0 ? errno : 0;
    struct stat st;
    if (fd >= 0)
    {
        if (fstat(fd, &st) != 0)
            e = errno;
        else if (!S_ISDIR(st.st_mode))
            e = ENOTDIR;
    }
    if (e)
    {
        if (fd >= 0)
            close(fd);
        mount_view_error = e;
        log_line("permissions: mount-view capture failed errno=%d", e);
        return;
    }
    mount_view = fd;
    mount_view_error = 0;
    log_line("permissions: granted mount-view descriptor preserved fd=%d device=%llu inode=%llu", fd,
             (unsigned long long)st.st_dev, (unsigned long long)st.st_ino);
    for (unsigned i = 0; i < 2; i++)
    {
        errno = 0;
        int compatibility_error=0;
        int probe=path_openat(mount_view,i?"ext1":"ext0",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK,0,&compatibility_error);
        int error=probe<0?errno:0;
        log_line("permissions: granted mount-view ext%u native-openat fd=%d errno=%d compatibility_errno=%d",i,probe,error,compatibility_error);
        if (probe >= 0)
            close(probe);
    }
}
int permissions_open_extended(unsigned index)
{
    if (index > 1)
    {
        errno = EINVAL;
        return -1;
    }
    if (mount_view < 0)
    {
        errno = mount_view_error;
        return -1;
    }
    return path_openat(mount_view,index?"ext1":"ext0",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK,0,NULL);
}
int permissions_dup_mount_view(void)
{
    if (mount_view < 0)
    {
        errno = mount_view_error;
        return -1;
    }
    return dup(mount_view);
}

static void release_application_root(void)
{
    if (application_root >= 0)
    {
        int result = close(application_root);
        application_root = -1;
        if (result != 0)
            log_line("permissions: root descriptor close failed (errno=%d)", errno);
    }
}

int permissions_init(void)
{
    if (active)
        return 1;
    errno = 0;
    int version = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_VERSION, (void *)0);
    int version_error = errno;
    /* Only this read-only version query may accept the known SDK status quirk. */
    if (version == -1 && version_error == GOLDHEN_SDK_VERSION)
    {
        version = GOLDHEN_SDK_VERSION;
        log_line("permissions: GoldHEN SDK 1.00 version received through errno=256");
    }
    if (version != GOLDHEN_SDK_VERSION)
    {
        log_line("permissions: GoldHEN SDK unavailable or unsupported (version=0x%x errno=%d)", version,
                 version_error);
        return 0;
    }
    /* Hold a reference to the original root while the SDK changes its view. */
    application_root = open("/", O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    struct stat entry;
    if (application_root < 0 || fstat(application_root, &entry) != 0 || !S_ISDIR(entry.st_mode))
    {
        log_line("permissions: cannot preserve application root (errno=%d)", errno);
        release_application_root();
        return 0;
    }
    memset(&saved_credentials, 0, sizeof(saved_credentials));
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_JAILBREAK, &saved_credentials);
    if (result != 0)
    {
        log_line("permissions: GoldHEN request failed (result=%d errno=%d)", result, errno);
        release_application_root();
        return 0;
    }
    active = 1;
    preserve_extended_roots();
    preserve_mount_view();
    elevated_saved = 0;
    selected_profile = -1;
    log_line("permissions: GoldHEN SDK 1.00 process permissions active; filesystem roots remain restricted");
    return 1;
}

int permissions_select_profile(unsigned profile)
{
    if (!active || profile >= PERMISSIONS_PROFILE_COUNT)
        return 0;
    if (selected_profile == (int)profile)
        return 1;
    if (!elevated_saved)
    {
        /* A nested SDK backup captures the current granted context. Both
         * snapshots remain private and the original is never modified. */
        memset(&elevated_credentials, 0, sizeof(elevated_credentials));
        errno = 0;
        int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_JAILBREAK, &elevated_credentials);
        if (result != 0)
        {
            log_line("permissions: granted-context snapshot failed (result=%d errno=%d)", result, errno);
            return 0;
        }
        elevated_saved = 1;
    }
    if (!saved_credentials.fd_cdir || !saved_credentials.fd_rdir || !elevated_credentials.cr_prison)
    {
        log_line("permissions: SDK snapshots lack required filesystem context; profile refused");
        return 0;
    }
    struct jailbreak_backup candidate = saved_credentials;
    /* Keep the original filesystem view and all POSIX IDs. Only fields from
     * the SDK's own granted snapshot may supply additional context. */
    if (profile & 4u)
        candidate.cr_prison = elevated_credentials.cr_prison;
    if (profile & 1u)
        memcpy(candidate.cr_caps, elevated_credentials.cr_caps, sizeof(candidate.cr_caps));
    if (profile & 2u)
        candidate.cr_paid = elevated_credentials.cr_paid;
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_UNJAILBREAK, &candidate);
    if (result != 0)
    {
        log_line("permissions: profile %u apply failed (result=%d errno=%d)", profile, result, errno);
        return 0;
    }
    selected_profile = (int)profile;
    log_line("permissions: profile %u applied with original filesystem view and POSIX IDs (prison=%s caps=%s "
             "authority=%s)",
             profile, profile & 4u ? "granted" : "original", profile & 1u ? "granted" : "original",
             profile & 2u ? "granted" : "original");
    return 1;
}

int permissions_stop(void)
{
    if (!active)
        return 1;
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_UNJAILBREAK, &saved_credentials);
    if (result != 0)
    {
        log_line("permissions: restoring credentials failed (result=%d errno=%d)", result, errno);
        return 0;
    }
    active = 0;
    elevated_saved = 0;
    selected_profile = -1;
    if (mount_view >= 0)
    {
        close(mount_view);
        mount_view = -1;
    }
    mount_view_error = ENXIO;
    for (unsigned i = 0; i < 2; i++)
    {
        if (extended_roots[i] >= 0) close(extended_roots[i]);
        extended_roots[i] = -1;
        extended_errors[i] = ENXIO;
    }
    release_application_root();
    memset(&saved_credentials, 0, sizeof(saved_credentials));
    memset(&elevated_credentials, 0, sizeof(elevated_credentials));
    log_line("permissions: original credentials restored");
    return 1;
}
#else
int permissions_dup_extended_root(unsigned index)
{
    (void)index;
    return -1;
}
int permissions_open_extended(unsigned index)
{
    (void)index;
    return -1;
}
int permissions_dup_mount_view(void)
{
    return -1;
}
int permissions_init(void)
{
    return 1;
}
int permissions_select_profile(unsigned profile)
{
    (void)profile;
    return 0;
}
int permissions_stop(void)
{
    return 1;
}
#endif
