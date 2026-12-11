#ifndef PERMISSIONS_H
#define PERMISSIONS_H

/* All calls precede application workers, except stop which follows their join. */
/* -1: fatal startup context failure; caller must abort before workers. */
int permissions_init(void);

/* Original view and IDs, then optional SDK-granted prison/caps/authority.
 * Only SDK-captured values are used; no kernel addresses or offsets are guessed. */
enum
{
    PERMISSIONS_PROFILE_COUNT = 8
};
int permissions_select_profile(unsigned profile);

/* Read-only handles for fixed extended-drive discovery. The /mnt descriptor is
 * captured once while the SDK-granted namespace is active; callers never change
 * cwd, root, credentials or authority after worker threads have started.
 * Caller owns each returned descriptor. index is 0 or 1, never a caller path. */
int permissions_open_extended(unsigned index);
int permissions_dup_mount_view(void);
/* Fixed absolute captures: read-only diagnostics only, not a fresh mount lookup.
 * Must never authorize writes or determine that a previously removed HD is back. */
int permissions_dup_extended_root(unsigned index);

/* Always restore the untouched original SDK backup. */
int permissions_stop(void);

#endif
