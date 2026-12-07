#ifndef PATH_H
#define PATH_H
#include <stddef.h>
#include <sys/stat.h>

/* Inspect without following the entry. If native PS4 lstat is refused, use a
 * no-follow descriptor for ordinary files/directories; symlinks stay refused. */
int path_lstat(const char *path, struct stat *entry);

/* Resolve an existing path, including symlinks, into a bounded caller-owned buffer. */
char *path_real(const char *path, char *resolved, size_t capacity);

#endif
