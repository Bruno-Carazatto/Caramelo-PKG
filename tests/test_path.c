#include "path.h"
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void compare(const char *path)
{
    char expected[PATH_MAX], actual[PATH_MAX];
    assert(realpath(path, expected));
    assert(path_real(path, actual, sizeof(actual)));
    assert(!strcmp(expected, actual));
}

int main(void)
{
    char root[] = "/tmp/ps4dm-path-XXXXXX", path[PATH_MAX], target[PATH_MAX], out[PATH_MAX];
    assert(mkdtemp(root));
    snprintf(path, sizeof(path), "%s/a", root); assert(!mkdir(path, 0700));
    snprintf(path, sizeof(path), "%s/b", root); assert(!mkdir(path, 0700));
    snprintf(target, sizeof(target), "%s/b/value", root);
    FILE *file = fopen(target, "w"); assert(file); fputs("test", file); fclose(file);
    compare(root);
    snprintf(path, sizeof(path), "%s//a/../b/./value", root); compare(path);
    snprintf(path, sizeof(path), "%s/a/relative", root); assert(!symlink("../b", path));
    snprintf(path, sizeof(path), "%s/a/relative/value", root); compare(path);
    snprintf(path, sizeof(path), "%s/absolute", root);
    snprintf(target, sizeof(target), "%s/b", root); assert(!symlink(target, path));
    snprintf(path, sizeof(path), "%s/absolute/../a/relative/value", root); compare(path);
    snprintf(path, sizeof(path), "%s/a/dangling", root); assert(!symlink("missing", path));
    assert(!path_real(path, out, sizeof(out)) && errno == ENOENT);
    snprintf(path, sizeof(path), "%s/a/cycle", root); assert(!symlink("cycle", path));
    assert(!path_real(path, out, sizeof(out)) && errno == ELOOP);
    snprintf(path, sizeof(path), "%s/b/value/..", root);
    assert(!path_real(path, out, sizeof(out)) && errno == ENOTDIR);
    snprintf(path, sizeof(path), "%s/b/value/", root);
    assert(!path_real(path, out, sizeof(out)) && errno == ENOTDIR);
    assert(!path_real(root, out, 2) && errno == ENAMETOOLONG);
    assert(!path_real(NULL, out, sizeof(out)) && errno == EINVAL);
    assert(!path_real("relative", out, sizeof(out)) && errno == EINVAL);
    snprintf(path, sizeof(path), "%s/absolute", root); assert(!unlink(path));
    snprintf(path, sizeof(path), "%s/a/relative", root); assert(!unlink(path));
    snprintf(path, sizeof(path), "%s/a/dangling", root); assert(!unlink(path));
    snprintf(path, sizeof(path), "%s/a/cycle", root); assert(!unlink(path));
    snprintf(path, sizeof(path), "%s/b/value", root); assert(!unlink(path));
    snprintf(path, sizeof(path), "%s/a", root); assert(!rmdir(path));
    snprintf(path, sizeof(path), "%s/b", root); assert(!rmdir(path));
    assert(!rmdir(root));
    puts("test_path: native component resolution matches POSIX; symlinks, cycles, missing targets and bounds passed");
    return 0;
}
