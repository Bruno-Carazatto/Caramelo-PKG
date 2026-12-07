#include "permissions.h"
#include "log.h"

#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_GOLDHEN)
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "GoldHEN.h"
#include "Syscall.h"

_Static_assert(sizeof(struct jailbreak_backup) == 72, "GoldHEN backup ABI changed");

static struct jailbreak_backup saved_credentials, elevated_credentials;
static int active, elevated_saved, selected_profile = -1;
static int application_root = -1;

static void release_application_root(void)
{
    if (application_root >= 0) {
        int result = close(application_root);
        application_root = -1;
        if (result != 0) log_line("permissions: root descriptor close failed (errno=%d)", errno);
    }
}

int permissions_init(void)
{
    if (active) return 1;
    errno = 0;
    int version = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_VERSION, (void *)0);
    int version_error = errno;
    /* Only this read-only version query may accept the known SDK status quirk. */
    if (version == -1 && version_error == GOLDHEN_SDK_VERSION) {
        version = GOLDHEN_SDK_VERSION;
        log_line("permissions: GoldHEN SDK 1.00 version received through errno=256");
    }
    if (version != GOLDHEN_SDK_VERSION) {
        log_line("permissions: GoldHEN SDK unavailable or unsupported (version=0x%x errno=%d)", version, version_error);
        return 0;
    }
    /* Hold a reference to the original root while the SDK changes its view. */
    application_root = open("/", O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    struct stat entry;
    if (application_root < 0 || fstat(application_root, &entry) != 0 || !S_ISDIR(entry.st_mode)) {
        log_line("permissions: cannot preserve application root (errno=%d)", errno);
        release_application_root();
        return 0;
    }
    memset(&saved_credentials, 0, sizeof(saved_credentials));
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_JAILBREAK, &saved_credentials);
    if (result != 0) {
        log_line("permissions: GoldHEN request failed (result=%d errno=%d)", result, errno);
        release_application_root();
        return 0;
    }
    active = 1;
    elevated_saved = 0;
    selected_profile = -1;
    log_line("permissions: GoldHEN SDK 1.00 process permissions active; filesystem roots remain restricted");
    return 1;
}

int permissions_select_profile(unsigned profile)
{
    if (!active || profile >= PERMISSIONS_PROFILE_COUNT) return 0;
    if (selected_profile == (int)profile) return 1;
    if (!elevated_saved) {
        /* A nested SDK backup captures the current granted context. Both
         * snapshots remain private and the original is never modified. */
        memset(&elevated_credentials, 0, sizeof(elevated_credentials));
        errno = 0;
        int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_JAILBREAK, &elevated_credentials);
        if (result != 0) {
            log_line("permissions: granted-context snapshot failed (result=%d errno=%d)", result, errno);
            return 0;
        }
        elevated_saved = 1;
    }
    if (!saved_credentials.fd_cdir || !saved_credentials.fd_rdir || !elevated_credentials.cr_prison) {
        log_line("permissions: SDK snapshots lack required filesystem context; profile refused");
        return 0;
    }
    struct jailbreak_backup candidate = saved_credentials;
    /* Keep the original filesystem view and all POSIX IDs. Only fields from
     * the SDK's own granted snapshot may supply additional context. */
    if (profile & 4u) candidate.cr_prison = elevated_credentials.cr_prison;
    if (profile & 1u) memcpy(candidate.cr_caps, elevated_credentials.cr_caps, sizeof(candidate.cr_caps));
    if (profile & 2u) candidate.cr_paid = elevated_credentials.cr_paid;
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_UNJAILBREAK, &candidate);
    if (result != 0) {
        log_line("permissions: profile %u apply failed (result=%d errno=%d)", profile, result, errno);
        return 0;
    }
    selected_profile = (int)profile;
    log_line("permissions: profile %u applied with original filesystem view and POSIX IDs (prison=%s caps=%s authority=%s)",
             profile, profile & 4u ? "granted" : "original", profile & 1u ? "granted" : "original", profile & 2u ? "granted" : "original");
    return 1;
}

int permissions_stop(void)
{
    if (!active) return 1;
    errno = 0;
    int result = orbis_syscall(500, (uint64_t)GOLDHEN_SDK_CMD_UNJAILBREAK, &saved_credentials);
    if (result != 0) {
        log_line("permissions: restoring credentials failed (result=%d errno=%d)", result, errno);
        return 0;
    }
    active = 0;
    elevated_saved = 0;
    selected_profile = -1;
    release_application_root();
    memset(&saved_credentials, 0, sizeof(saved_credentials));
    memset(&elevated_credentials, 0, sizeof(elevated_credentials));
    log_line("permissions: original credentials restored");
    return 1;
}
#else
int permissions_init(void) { return 1; }
int permissions_select_profile(unsigned profile) { (void)profile; return 0; }
int permissions_stop(void) { return 1; }
#endif
