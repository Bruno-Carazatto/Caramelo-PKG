#include "path.h"
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char root[] = "/tmp/ps4dm-metadata.XXXXXX";
    char file[PATH_MAX], link[PATH_MAX], fifo[PATH_MAX], out[PATH_MAX];
    struct stat entry;
    assert(mkdtemp(root));
    assert(path_lstat(root, &entry) == 0 && S_ISDIR(entry.st_mode));
    assert(path_real(root, out, sizeof(out)) && !strcmp(root, out));
    snprintf(file, sizeof(file), "%s/file", root);
    FILE *f = fopen(file, "wb"); assert(f); fputs("data", f); fclose(f);
    assert(path_lstat(file, &entry) == 0 && S_ISREG(entry.st_mode) && entry.st_size == 4);
    assert(path_real(file, out, sizeof(out)) && !strcmp(file, out));
    snprintf(link, sizeof(link), "%s/link", root);
    assert(symlink("file", link) == 0);
    assert(path_lstat(link, &entry) == -1 && errno == ELOOP);
    assert(!path_real(link, out, sizeof(out)) && errno == ELOOP);
    assert(unlink(link) == 0 && symlink(root, link) == 0);
    assert(!path_real(link, out, sizeof(out)) && errno == ELOOP);
    assert(unlink(link) == 0 && symlink("/etc", link) == 0);
    assert(!path_real(link, out, sizeof(out)) && errno == ELOOP);
    assert(unlink(link) == 0 && symlink("missing", link) == 0);
    assert(!path_real(link, out, sizeof(out)) && errno == ENOENT);
    assert(unlink(link) == 0);
    snprintf(fifo, sizeof(fifo), "%s/fifo", root);
    assert(mkfifo(fifo, 0600) == 0);
    assert(path_lstat(fifo, &entry) == -1 && errno == ENOTSUP);
    assert(unlink(fifo) == 0 && unlink(file) == 0 && rmdir(root) == 0);
    puts("test_path_metadata: refused lstat uses descriptors for regular files/directories; file, directory, external and dangling symlinks plus FIFOs stay refused");
    return 0;
}
