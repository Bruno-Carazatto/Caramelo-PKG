#include "permissions.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "GoldHEN.h"

static struct jailbreak_backup original, granted, current;
static int fake_nodes[8]; /* Opaque snapshot values, never dereferenced. */
static int version = GOLDHEN_SDK_VERSION, version_error = ENOSYS;
static int acquire_fail, capture_fail, incomplete_capture, apply_fail, restore_fail;
static int root_open_fail, root_stat_fail, root_not_directory, root_opened, opens, closes;
static int grants, applies, restores, provision_fatal, bootstrap_restore_fail, bootstrap_apply_fail, bootstrap_writes;
int drive_boot_prepare(void)
{
    struct jailbreak_backup expected=granted;
    expected.cr_uid=original.cr_uid;expected.cr_ruid=original.cr_ruid;
    expected.cr_rgid=original.cr_rgid;expected.cr_groups=original.cr_groups;
    assert(!memcmp(&current,&expected,sizeof(current)));
    bootstrap_writes++;
    return 1;
}
int drive_boot_provision(unsigned owner,unsigned group)
{
    assert(owner==original.cr_uid && group==original.cr_rgid);
    assert(!memcmp(&current,&granted,sizeof(current)));
    return !provision_fatal;
}
static int capture_enabled, capture_bad_type, capture_bad_stat, captured[2], captures, capture_closes;
static int mount_opened, mount_opens, mount_closes, mount_fail, mount_stat_fail, mount_not_dir,
    extended_opens;

void log_line(const char *format, ...)
{
    (void)format;
}
int open(const char *path, int flags, ...)
{
    if (!strcmp(path, "/data/ps4dm") || !strcmp(path, "/data/ps4dm/downloads"))
    {
        errno = ENOENT;
        return -1;
    }
    if (!strcmp(path, "/mnt/ext0") || !strcmp(path, "/mnt/ext1"))
    {
        assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK));
        assert(!memcmp(&current, &granted, sizeof(current)));
        if (!capture_enabled) { errno=ENOENT; return -1; }
        int i = !strcmp(path, "/mnt/ext1");
        assert(!captured[i]); captured[i]=1; captures++;
        return 130+i;
    }
    assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW));
    if (!strcmp(path, "/mnt"))
    {
        assert(!memcmp(&current, &granted, sizeof(current)));
        if (mount_fail)
        {
            errno = EACCES;
            return -1;
        }
        assert(!mount_opened);
        mount_opened = 1;
        mount_opens++;
        return 124;
    }
    assert(!strcmp(path, "/"));
    if (root_open_fail)
    {
        errno = EACCES;
        return -1;
    }
    assert(!root_opened);
    root_opened = 1;
    opens++;
    return 123;
}
int fstat(int fd, struct stat *st)
{
    if (fd == 130 || fd == 131)
    {
        assert(captured[fd-130]);
        if (capture_bad_stat) { errno=EIO;return -1; }
        memset(st,0,sizeof(*st)); st->st_mode=capture_bad_type?S_IFREG:S_IFDIR;
        return 0;
    }
    if (fd == 125) { memset(st,0,sizeof(*st));st->st_mode=S_IFDIR;return 0; }
    if (fd == 124)
    {
        assert(mount_opened);
        if (mount_stat_fail)
        {
            errno = EIO;
            return -1;
        }
        memset(st, 0, sizeof(*st));
        st->st_mode = mount_not_dir ? S_IFREG : S_IFDIR;
        return 0;
    }
    assert(fd == 123 && root_opened);
    if (root_stat_fail)
    {
        errno = EIO;
        return -1;
    }
    memset(st, 0, sizeof(*st));
    st->st_mode = root_not_directory ? S_IFREG : S_IFDIR;
    return 0;
}
int close(int fd)
{
    if (fd == 130 || fd == 131)
    {
        assert(captured[fd-130]);captured[fd-130]=0;capture_closes++;return 0;
    }
    if (fd == 140 || fd == 141) return 0;
    if (fd == 124)
    {
        assert(mount_opened);
        mount_opened = 0;
        mount_closes++;
        return 0;
    }
    if (fd == 125 || fd == 126)
        return 0;
    assert(fd == 123 && root_opened);
    root_opened = 0;
    closes++;
    return 0;
}
int openat(int fd, const char *path, int flags, ...)
{
    assert(fd == 124 && mount_opened);
    assert(!strcmp(path, "ext0") || !strcmp(path, "ext1"));
    assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK));
    extended_opens++;
    return 125;
}
int dup(int fd)
{
    if (fd == 130 || fd == 131) { assert(captured[fd-130]);return fd+10; }
    assert(fd == 124 && mount_opened);
    return 126;
}
int orbis_syscall(int number, ...)
{
    assert(number == 500); /* No chroot, set-ID or guessed-address operations. */
    va_list args;
    va_start(args, number);
    uint64_t command = va_arg(args, uint64_t);
    void *data = va_arg(args, void *);
    va_end(args);
    if (command == GOLDHEN_SDK_CMD_VERSION)
    {
        assert(!data);
        if (version < 0)
            errno = version_error;
        return version;
    }
    assert(data && root_opened);
    if (command == GOLDHEN_SDK_CMD_JAILBREAK)
    {
        grants++;
        int nested = memcmp(&current, &original, sizeof(current)) != 0;
        if (acquire_fail || (nested && capture_fail))
        {
            errno = EPERM;
            return -1;
        }
        memcpy(data, &current, sizeof(current));
        if (nested && incomplete_capture)
            ((struct jailbreak_backup *)data)->cr_prison = NULL;
        current = granted;
        return 0;
    }
    assert(command == GOLDHEN_SDK_CMD_UNJAILBREAK);
    struct jailbreak_backup *candidate = data;
    if (!memcmp(candidate, &original, sizeof(original)))
    {
        restores++;
        if (restore_fail)
        {
            errno = EPERM;
            return -1;
        }
    }
    else if (!memcmp(candidate,&granted,sizeof(granted)))
    {
        applies++;
        if (bootstrap_restore_fail) { errno=EPERM;return -1; }
    }
    else if (candidate->fd_rdir==granted.fd_rdir)
    {
        struct jailbreak_backup expected=granted;
        expected.cr_uid=original.cr_uid;expected.cr_ruid=original.cr_ruid;
        expected.cr_rgid=original.cr_rgid;expected.cr_groups=original.cr_groups;
        assert(!memcmp(candidate,&expected,sizeof(expected)));
        applies++;
        if (bootstrap_apply_fail) { errno=EPERM;return -1; }
    }
    else
    {
        applies++;
        assert(candidate->cr_prison == granted.cr_prison || candidate->cr_prison == original.cr_prison);
        assert(candidate->cr_uid == original.cr_uid && candidate->cr_ruid == original.cr_ruid);
        assert(candidate->cr_rgid == original.cr_rgid && candidate->cr_groups == original.cr_groups);
        assert(candidate->fd_cdir == original.fd_cdir && candidate->fd_rdir == original.fd_rdir &&
               candidate->fd_jdir == original.fd_jdir);
        assert(candidate->cr_paid == original.cr_paid || candidate->cr_paid == granted.cr_paid);
        assert(!memcmp(candidate->cr_caps, original.cr_caps, sizeof(original.cr_caps)) ||
               !memcmp(candidate->cr_caps, granted.cr_caps, sizeof(granted.cr_caps)));
        if (apply_fail)
        {
            errno = EPERM;
            return -1;
        }
    }
    current = *candidate;
    return 0;
}
static void stopped(void)
{
    assert(permissions_stop());
    assert(!root_opened && !mount_opened && !memcmp(&current, &original, sizeof(current)));
}
int main(void)
{
    original = (struct jailbreak_backup){.cr_uid = 1,
                                         .cr_ruid = 2,
                                         .cr_rgid = 3,
                                         .cr_groups = 4,
                                         .cr_paid = 0x111,
                                         .cr_caps = {0x123, 0x456},
                                         .cr_prison = &fake_nodes[0],
                                         .fd_cdir = &fake_nodes[1],
                                         .fd_jdir = &fake_nodes[2],
                                         .fd_rdir = &fake_nodes[3]};
    granted = (struct jailbreak_backup){.cr_paid = 0x222,
                                        .cr_caps = {UINT64_MAX, UINT64_MAX},
                                        .cr_prison = &fake_nodes[4],
                                        .fd_cdir = &fake_nodes[5],
                                        .fd_jdir = &fake_nodes[6],
                                        .fd_rdir = &fake_nodes[7]};
    current = original;
    assert(!permissions_select_profile(0));
    version = -1;
    assert(!permissions_init() && !root_opened && grants == 0);
    version = 0x200;
    assert(!permissions_init() && grants == 0);
    version = -1;
    version_error = 0x200;
    assert(!permissions_init() && grants == 0);
    version_error = GOLDHEN_SDK_VERSION;
    assert(permissions_init());
    stopped();
    version = GOLDHEN_SDK_VERSION;
    root_open_fail = 1;
    assert(!permissions_init() && !root_opened);
    root_open_fail = 0;
    root_stat_fail = 1;
    assert(!permissions_init() && !root_opened);
    root_stat_fail = 0;
    root_not_directory = 1;
    assert(!permissions_init() && !root_opened);
    root_not_directory = 0;
    acquire_fail = 1;
    assert(!permissions_init() && !root_opened);
    acquire_fail = 0;
    mount_fail = 1;
    assert(permissions_init());
    assert(permissions_open_extended(0) < 0 && errno == EACCES);
    stopped();
    mount_fail = 0;
    mount_stat_fail = 1;
    assert(permissions_init() && !mount_opened);
    stopped();
    mount_stat_fail = 0;
    mount_not_dir = 1;
    assert(permissions_init() && !mount_opened);
    stopped();
    mount_not_dir = 0;
    assert(permissions_init());
    int grants_before = grants, opens_before = opens;
    assert(permissions_init() && grants == grants_before && opens == opens_before);
    assert(!permissions_select_profile(PERMISSIONS_PROFILE_COUNT));
    for (unsigned p = 0; p < PERMISSIONS_PROFILE_COUNT; p++)
    {
        assert(permissions_select_profile(p));
        assert(current.cr_paid == ((p & 2u) ? granted.cr_paid : original.cr_paid));
        assert(
            !memcmp(current.cr_caps, (p & 1u) ? granted.cr_caps : original.cr_caps, sizeof(current.cr_caps)));
        assert(current.cr_prison == ((p & 4u) ? granted.cr_prison : original.cr_prison));
        int commands_before = applies + restores;
        assert(permissions_select_profile(p) && applies + restores == commands_before);
    }
    int commands_before = grants + applies + restores;
    struct jailbreak_backup before = current;
    assert(permissions_open_extended(0) == 125);
    close(125);
    assert(permissions_open_extended(1) == 125);
    close(125);
    assert(permissions_dup_mount_view() == 126);
    close(126);
    int attempts = extended_opens;
    assert(permissions_open_extended(2) < 0 && errno == EINVAL && extended_opens == attempts);
    assert(commands_before == grants + applies + restores && !memcmp(&before, &current, sizeof(current)));
    assert(grants == grants_before + 1); /* Granted context captured once. */
    restore_fail = 1;
    assert(!permissions_stop() && root_opened && mount_opened);
    restore_fail = 0;
    stopped();
    assert(permissions_init());
    capture_fail = 1;
    assert(!permissions_select_profile(0));
    capture_fail = 0;
    stopped();
    assert(permissions_init());
    incomplete_capture = 1;
    assert(!permissions_select_profile(0));
    incomplete_capture = 0;
    stopped();
    assert(permissions_init());
    apply_fail = 1;
    assert(!permissions_select_profile(1));
    apply_fail = 0;
    stopped();
    capture_enabled = 1;
    assert(permissions_init());
    assert(permissions_select_profile(1));
    commands_before = grants + applies + restores;
    assert(permissions_dup_extended_root(0) == 140);
    assert(permissions_dup_extended_root(1) == 141);
    assert(permissions_dup_extended_root(2) < 0 && errno == EINVAL);
    assert(grants + applies + restores == commands_before);
    restore_fail = 1;
    assert(!permissions_stop() && captured[0] && captured[1]);
    restore_fail = 0;
    stopped();
    assert(!captured[0] && !captured[1]);
    assert(permissions_dup_extended_root(0) < 0 && errno == ENXIO);
    capture_bad_type = 1;
    assert(permissions_init());
    assert(permissions_dup_extended_root(0) < 0 && errno == ENOTDIR);
    stopped();
    capture_bad_type = 0;
    capture_bad_stat = 1;
    assert(permissions_init());
    assert(permissions_dup_extended_root(1) < 0 && errno == EIO);
    stopped();
    capture_bad_stat = 0;
    assert(captures == capture_closes);
    provision_fatal=1;
    assert(permissions_init()==-1 && permissions_init()==-1);
    stopped();provision_fatal=0;
    bootstrap_restore_fail=1;
    assert(permissions_init()==-1 && permissions_init()==-1);
    stopped();bootstrap_restore_fail=0;
    int writes_before=bootstrap_writes;
    bootstrap_apply_fail=1;
    assert(permissions_init() && bootstrap_writes==writes_before);
    stopped();bootstrap_apply_fail=0;
    int restores_before = restores;
    assert(permissions_stop() && restores == restores_before);
    assert(!permissions_select_profile(0) && opens == closes && mount_opens == mount_closes);
    puts("test_permissions: original/granted snapshots, eight bounded profiles, IDs/view preservation, "
         "refusal, backup restore and descriptor lifecycle passed");
    return 0;
}
