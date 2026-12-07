#ifndef ORBIS_ABI_H
#define ORBIS_ABI_H

/* Included before system headers in the PS4 build. OpenOrbis 0.5.4 defines
 * mode_t twice; its first (32-bit) definition shifts struct stat by eight
 * bytes. The native Orbis/FreeBSD layout uses 16-bit mode_t and nlink_t. */
#ifdef PS4DM_ORBIS
#if defined(__DEFINED_mode_t) || defined(__DEFINED_nlink_t)
#error "orbis_abi.h must precede SDK type declarations"
#endif
typedef unsigned short mode_t;
typedef unsigned short nlink_t;
#define __DEFINED_mode_t
#define __DEFINED_nlink_t
#include <stddef.h>
#include <sys/stat.h>
_Static_assert(sizeof(mode_t) == 2 && sizeof(nlink_t) == 2, "Orbis mode/link ABI");
_Static_assert(sizeof(struct stat) == 120, "Orbis stat ABI size");
_Static_assert(offsetof(struct stat, st_mode) == 8, "Orbis mode offset");
_Static_assert(offsetof(struct stat, st_nlink) == 10, "Orbis link offset");
_Static_assert(offsetof(struct stat, st_mtim) == 40, "Orbis mtime offset");
_Static_assert(offsetof(struct stat, st_size) == 72, "Orbis size offset");
#endif

#endif
