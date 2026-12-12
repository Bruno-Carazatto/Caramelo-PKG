#include "path.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef PS4DM_ORBIS
#include <sys/syscall.h>
#include "Syscall.h"
#endif

#ifdef PS4DM_TEST_NATIVE_AT
int path_test_native_openat(int parent, const char *name, int flags, mode_t mode);
#endif
static int relative_open(int parent, const char *name, int flags, mode_t mode)
{
#ifdef PS4DM_ORBIS
    return orbis_syscall(SYS_openat, parent, name, flags, mode);
#elif defined(PS4DM_TEST_NATIVE_AT)
    return path_test_native_openat(parent, name, flags, mode);
#else
    return openat(parent, name, flags, mode);
#endif
}
int path_unlinkat(int parent, const char *name)
{
    if(parent<0 || !name || !*name || strchr(name,'/') || !strcmp(name,".") || !strcmp(name,"..") || strlen(name)>255){errno=EINVAL;return -1;}
#ifdef PS4DM_ORBIS
    return orbis_syscall(SYS_unlinkat,parent,name,0);
#else
    return unlinkat(parent,name,0);
#endif
}
int path_openat(int parent, const char *name, int flags, mode_t mode, int *compatibility_errno)
{
    if (compatibility_errno)
        *compatibility_errno = 0;
    if (parent < 0)
    {
        errno = EBADF;
        return -1;
    }
    if (!name || !*name || strchr(name, '/') || !strcmp(name, ".") || !strcmp(name, "..") ||
        strlen(name) > 255 || (flags & O_TRUNC) || ((flags & O_CREAT) && !(flags & O_EXCL)))
    {
        errno = EINVAL;
        return -1;
    }
    flags |= O_NOFOLLOW | O_NONBLOCK;
    int directory = !!(flags & O_DIRECTORY);
    int fd = relative_open(parent, name, flags, mode);
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_NATIVE_AT)
    if (fd < 0 && errno == EINVAL && directory)
    {
        if (compatibility_errno)
            *compatibility_errno = EINVAL;
        fd = relative_open(parent, name, flags & ~O_DIRECTORY, mode);
    }
#endif
    if (fd < 0)
        return -1;
    if (directory)
    {
        struct stat st;
        int r = fstat(fd, &st);
        if (r != 0 || !S_ISDIR(st.st_mode))
        {
            int e = r != 0 ? errno : ENOTDIR;
            close(fd);
            errno = e;
            return -1;
        }
    }
    return fd;
}

int path_lstat(const char *path, struct stat *entry)
{
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_LSTAT_DENIED)
#ifdef PS4DM_ORBIS
    if (orbis_syscall(SYS_lstat, path, entry) == 0) return 0;
#else
    errno = EPERM;
#endif
    if (errno != EPERM && errno != EACCES && errno != ENOSYS) return -1;
    /* Some application credentials permit open/fstat but refuse lstat. Never
     * substitute following stat for lstat: inspect an O_NOFOLLOW descriptor.
     * The preliminary type check avoids opening devices, FIFOs and sockets. */
    struct stat preliminary;
    if (stat(path, &preliminary) != 0) return -1;
    if (!S_ISREG(preliminary.st_mode) && !S_ISDIR(preliminary.st_mode)) {
        errno = ENOTSUP;
        return -1;
    }
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0) return -1;
    int result = fstat(fd, entry);
    int query_error = errno;
    int closed = close(fd);
    if (result != 0) { errno = query_error; return -1; }
    if (closed != 0) return -1;
    if (!S_ISREG(entry->st_mode) && !S_ISDIR(entry->st_mode)) {
        errno = ENOTSUP;
        return -1;
    }
    return 0;
#else
    return lstat(path, entry);
#endif
}

#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_NATIVE_PATH)
static ssize_t path_readlink(const char *path, char *target, size_t capacity)
{
#if defined(PS4DM_TEST_READLINK_DENIED)
    (void)path; (void)target; (void)capacity;
    errno = EACCES;
    return -1;
#elif defined(PS4DM_ORBIS)
    return orbis_syscall(SYS_readlink, path, target, capacity);
#else
    return readlink(path, target, capacity);
#endif
}

static void parent_path(char *path)
{
    char *slash = strrchr(path, '/');
    if (slash == path) path[1] = 0;
    else if (slash) *slash = 0;
}
#endif

char *path_real(const char *path, char *resolved, size_t capacity)
{
    if (!path || !resolved || !capacity) { errno = EINVAL; return NULL; }
#if defined(PS4DM_ORBIS) || defined(PS4DM_TEST_NATIVE_PATH)
    /* OpenOrbis realpath depends on /proc/self/fd and its readlink stub is ENOSYS.
     * Resolve components using the native PS4 readlink syscall instead. */
    char pending[PATH_MAX], result[PATH_MAX] = "/";
    unsigned links = 0;
    if (path[0] != '/') { errno = EINVAL; return NULL; }
    if (strlen(path) >= sizeof(pending)) { errno = ENAMETOOLONG; return NULL; }
    strcpy(pending, path);
    while (pending[0]) {
        size_t leading = strspn(pending, "/");
        if (leading) memmove(pending, pending + leading, strlen(pending + leading) + 1);
        if (!pending[0]) break;
        char component[PATH_MAX], rest[PATH_MAX], target[PATH_MAX];
        const char *slash = strchr(pending, '/');
        size_t length = slash ? (size_t)(slash - pending) : strlen(pending);
        memcpy(component, pending, length);
        component[length] = 0;
        strcpy(rest, slash ? slash : "");
        strcpy(pending, rest);
        if (!strcmp(component, ".")) continue;
        if (!strcmp(component, "..")) { parent_path(result); continue; }
        size_t used = strlen(result), separator = used > 1 ? 1 : 0;
        if (used + separator + length >= sizeof(result)) { errno = ENAMETOOLONG; return NULL; }
        if (separator) result[used++] = '/';
        memcpy(result + used, component, length + 1);
        struct stat entry;
        if (path_lstat(result, &entry) != 0) return NULL;
        if (S_ISLNK(entry.st_mode)) {
            ssize_t n = path_readlink(result, target, sizeof(target) - 1);
            if (n < 0) return NULL;
            if (++links > 40) { errno = ELOOP; return NULL; }
            if (n == 0) { errno = ENOENT; return NULL; }
            if ((size_t)n >= sizeof(target) - 1) { errno = ENAMETOOLONG; return NULL; }
            target[n] = 0;
            if ((size_t)n + strlen(rest) >= sizeof(pending)) { errno = ENAMETOOLONG; return NULL; }
            strcpy(pending, target);
            strcat(pending, rest);
            if (target[0] == '/') strcpy(result, "/");
            else parent_path(result);
            continue;
        }
        if (pending[0]) {
            if (!S_ISDIR(entry.st_mode)) { errno = ENOTDIR; return NULL; }
        }
    }
    struct stat st;
    if (stat(result, &st) != 0) return NULL;
#else
    char result[PATH_MAX];
    if (!realpath(path, result)) return NULL;
#endif
    if (strlen(result) >= capacity) { errno = ENAMETOOLONG; return NULL; }
    strcpy(resolved, result);
    return resolved;
}
