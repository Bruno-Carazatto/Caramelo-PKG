#ifndef PATH_H
#define PATH_H
#include <stddef.h>
#include <sys/stat.h>

/* Inspect without following the entry. If native PS4 lstat is refused, use a
 * no-follow descriptor for ordinary files/directories; symlinks stay refused. */
int path_lstat(const char *path, struct stat *entry);

/* One relative component only. Preserves NOFOLLOW/NONBLOCK and requires
 * exclusive creation. On PS4 use the SDK-named native openat syscall; for an
 * EINVAL directory flag retry, fstat must still prove an actual directory.
 * compatibility_errno reports the initial EINVAL, not the final result. */
int path_openat(int parent, const char *name, int flags, mode_t mode, int *compatibility_errno);

/* Remove one entry relative to a directory descriptor; never accepts a path. */
int path_unlinkat(int parent, const char *name);

/* Resolve an existing path, including symlinks, into a bounded caller-owned buffer. */
char *path_real(const char *path, char *resolved, size_t capacity);

#endif
