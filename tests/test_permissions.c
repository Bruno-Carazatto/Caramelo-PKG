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
static int grants, applies, restores;

void log_line(const char *format, ...) { (void)format; }
int open(const char *path, int flags, ...)
{
    assert(!strcmp(path, "/") && flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW));
    if (root_open_fail) { errno = EACCES; return -1; }
    assert(!root_opened); root_opened = 1; opens++; return 123;
}
int fstat(int fd, struct stat *st)
{
    assert(fd == 123 && root_opened);
    if (root_stat_fail) { errno = EIO; return -1; }
    memset(st, 0, sizeof(*st)); st->st_mode = root_not_directory ? S_IFREG : S_IFDIR;
    return 0;
}
int close(int fd)
{
    assert(fd == 123 && root_opened); root_opened = 0; closes++; return 0;
}
int orbis_syscall(int number, ...)
{
    assert(number == 500); /* No chroot, set-ID or guessed-address operations. */
    va_list args; va_start(args, number);
    uint64_t command = va_arg(args, uint64_t); void *data = va_arg(args, void *); va_end(args);
    if (command == GOLDHEN_SDK_CMD_VERSION) {
        assert(!data); if (version < 0) errno = version_error; return version;
    }
    assert(data && root_opened);
    if (command == GOLDHEN_SDK_CMD_JAILBREAK) {
        grants++;
        int nested = memcmp(&current, &original, sizeof(current)) != 0;
        if (acquire_fail || (nested && capture_fail)) { errno = EPERM; return -1; }
        memcpy(data, &current, sizeof(current));
        if (nested && incomplete_capture) ((struct jailbreak_backup *)data)->cr_prison = NULL;
        current = granted;
        return 0;
    }
    assert(command == GOLDHEN_SDK_CMD_UNJAILBREAK);
    struct jailbreak_backup *candidate = data;
    if (!memcmp(candidate, &original, sizeof(original))) {
        restores++;
        if (restore_fail) { errno = EPERM; return -1; }
    } else {
        applies++;
        assert(candidate->cr_prison == granted.cr_prison || candidate->cr_prison == original.cr_prison);
        assert(candidate->cr_uid == original.cr_uid && candidate->cr_ruid == original.cr_ruid);
        assert(candidate->cr_rgid == original.cr_rgid && candidate->cr_groups == original.cr_groups);
        assert(candidate->fd_cdir == original.fd_cdir && candidate->fd_rdir == original.fd_rdir && candidate->fd_jdir == original.fd_jdir);
        assert(candidate->cr_paid == original.cr_paid || candidate->cr_paid == granted.cr_paid);
        assert(!memcmp(candidate->cr_caps, original.cr_caps, sizeof(original.cr_caps)) ||
               !memcmp(candidate->cr_caps, granted.cr_caps, sizeof(granted.cr_caps)));
        if (apply_fail) { errno = EPERM; return -1; }
    }
    current = *candidate;
    return 0;
}
static void stopped(void)
{
    assert(permissions_stop());
    assert(!root_opened && !memcmp(&current, &original, sizeof(current)));
}
int main(void)
{
    original = (struct jailbreak_backup){ .cr_uid=1, .cr_ruid=2, .cr_rgid=3, .cr_groups=4,
        .cr_paid=0x111, .cr_caps={0x123,0x456}, .cr_prison=&fake_nodes[0],
        .fd_cdir=&fake_nodes[1], .fd_jdir=&fake_nodes[2], .fd_rdir=&fake_nodes[3] };
    granted = (struct jailbreak_backup){ .cr_paid=0x222, .cr_caps={UINT64_MAX,UINT64_MAX},
        .cr_prison=&fake_nodes[4], .fd_cdir=&fake_nodes[5], .fd_jdir=&fake_nodes[6], .fd_rdir=&fake_nodes[7] };
    current = original;
    assert(!permissions_select_profile(0));
    version=-1; assert(!permissions_init() && !root_opened && grants==0);
    version=0x200; assert(!permissions_init() && grants==0);
    version=-1; version_error=0x200; assert(!permissions_init() && grants==0);
    version_error=GOLDHEN_SDK_VERSION; assert(permissions_init()); stopped();
    version=GOLDHEN_SDK_VERSION;
    root_open_fail=1; assert(!permissions_init() && !root_opened); root_open_fail=0;
    root_stat_fail=1; assert(!permissions_init() && !root_opened); root_stat_fail=0;
    root_not_directory=1; assert(!permissions_init() && !root_opened); root_not_directory=0;
    acquire_fail=1; assert(!permissions_init() && !root_opened); acquire_fail=0;
    assert(permissions_init());
    int grants_before=grants, opens_before=opens;
    assert(permissions_init() && grants==grants_before && opens==opens_before);
    assert(!permissions_select_profile(PERMISSIONS_PROFILE_COUNT));
    for (unsigned p=0;p<PERMISSIONS_PROFILE_COUNT;p++) {
        assert(permissions_select_profile(p));
        assert(current.cr_paid == ((p&2u) ? granted.cr_paid : original.cr_paid));
        assert(!memcmp(current.cr_caps, (p&1u) ? granted.cr_caps : original.cr_caps, sizeof(current.cr_caps)));
        assert(current.cr_prison == ((p&4u) ? granted.cr_prison : original.cr_prison));
        int commands_before=applies+restores; assert(permissions_select_profile(p) && applies+restores==commands_before);
    }
    assert(grants==grants_before+1); /* Granted context captured once. */
    restore_fail=1; assert(!permissions_stop() && root_opened);
    restore_fail=0; stopped();
    assert(permissions_init()); capture_fail=1; assert(!permissions_select_profile(0)); capture_fail=0; stopped();
    assert(permissions_init()); incomplete_capture=1; assert(!permissions_select_profile(0)); incomplete_capture=0; stopped();
    assert(permissions_init()); apply_fail=1; assert(!permissions_select_profile(1)); apply_fail=0; stopped();
    int restores_before=restores; assert(permissions_stop() && restores==restores_before);
    assert(!permissions_select_profile(0) && opens==closes);
    puts("test_permissions: original/granted snapshots, eight bounded profiles, IDs/view preservation, refusal, backup restore and descriptor lifecycle passed");
    return 0;
}
