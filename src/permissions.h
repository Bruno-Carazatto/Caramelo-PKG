#ifndef PERMISSIONS_H
#define PERMISSIONS_H

/* All calls precede application workers, except stop which follows their join. */
int permissions_init(void);

/* Original view and IDs, then optional SDK-granted prison/caps/authority.
 * Only SDK-captured values are used; no kernel addresses or offsets are guessed. */
enum { PERMISSIONS_PROFILE_COUNT = 8 };
int permissions_select_profile(unsigned profile);

/* Always restore the untouched original SDK backup. */
int permissions_stop(void);

#endif
