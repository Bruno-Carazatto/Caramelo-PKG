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
    char root[] = "/tmp/ps4dm-path-denied.XXXXXX";
    char regular[PATH_MAX], link[PATH_MAX], out[PATH_MAX];
    assert(mkdtemp(root));
    assert(path_real(root, out, sizeof(out)) && !strcmp(root, out));
    snprintf(regular, sizeof(regular), "%s/file", root);
    FILE *f = fopen(regular, "wb"); assert(f); fputs("unchanged", f); fclose(f);
    assert(path_real(regular, out, sizeof(out)) && !strcmp(regular, out));
    snprintf(link, sizeof(link), "%s/link", root);
    assert(symlink("file", link) == 0);
    assert(!path_real(link, out, sizeof(out)) && errno == EACCES);
    assert(unlink(link) == 0);
    assert(symlink("/etc", link) == 0);
    assert(!path_real(link, out, sizeof(out)) && errno == EACCES);
    assert(unlink(link) == 0);
    assert(unlink(regular) == 0 && rmdir(root) == 0);
    puts("test_path_denied: ordinary paths work without readlink; unreadable internal and external symlinks remain rejected");
    return 0;
}
