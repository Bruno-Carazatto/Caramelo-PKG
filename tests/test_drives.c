#include "drives.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char base[1024], external[1024], old_root[1100];
static int swap_on_open;
void drives_test_event(const char *stage)
{
    if (swap_on_open && !strcmp(stage, "opened"))
    {
        swap_on_open = 0;
        assert(rename(external, old_root) == 0);
        assert(mkdir(external, 0700) == 0);
    }
}
static void path(char *out, size_t n, const char *suffix)
{
    assert(snprintf(out, n, "%s%s", external, suffix) < (int)n);
}
static void write_file(const char *p, const char *text)
{
    FILE *f = fopen(p, "wb");
    assert(f);
    fputs(text, f);
    assert(!fclose(f));
}
static void expect_file(const char *p, const char *text)
{
    char buf[128] = {0};
    FILE *f = fopen(p, "rb");
    assert(f);
    assert(fread(buf, 1, sizeof(buf) - 1, f) == strlen(text));
    fclose(f);
    assert(!strcmp(buf, text));
}
static int contents(const char *p)
{
    DIR *d = opendir(p);
    assert(d);
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)))
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, ".."))
            n++;
    closedir(d);
    return n;
}
int main(void)
{
    char pattern[] = "/tmp/drives-test.XXXXXX";
    assert(mkdtemp(pattern));
    snprintf(base, sizeof(base), "%s", pattern);
    assert(snprintf(external, sizeof(external), "%s/extended", base) < (int)sizeof(external));
    assert(mkdir(external, 0700) == 0);
    snprintf(old_root, sizeof(old_root), "%s/old", base);
    drives_init(base);
    drives_test_configure(1, external, 1);
    char missing[1100];
    snprintf(missing, sizeof(missing), "%s/missing", base);
    drives_test_configure(2, missing, 0);
    drive_info_t d;
    assert(drives_get(0, &d) && d.mounted && d.free >= 0 && d.total > 0);
    assert(drives_get(1, &d) && d.mounted && !strcmp(d.status, "available") && !strcmp(d.test, "not_run"));
    assert(contents(external) == 0); // GET never creates directories
    assert(drives_get(2, &d) && !d.mounted && d.free == -1 && !strcmp(d.status, "not_connected"));
    char error[192] = "", owned[1100], downloads[1100], keep[1200];
    path(owned, sizeof(owned), "/ps4dm");
    path(downloads, sizeof(downloads), "/ps4dm/downloads");
    snprintf(keep, sizeof(keep), "%s/keep.pkg", downloads);
    assert(!drives_verify("internal", error, sizeof(error)));
    assert(!drives_verify("../../user/app", error, sizeof(error)));
    assert(contents(external) == 0);
    // A plain directory on the internal filesystem is not an attached HD.
    drives_test_configure(1, external, 0);
    assert(!drives_verify("ext0", error, sizeof(error)));
    assert(contents(external) == 0);
    drives_test_configure(1, external, 1);
    // Refusal must not chmod a preexisting directory or touch unrelated data.
    assert(chmod(external, 0500) == 0);
    assert(!drives_verify("ext0", error, sizeof(error)));
    assert(drives_get(1, &d) && !strcmp(d.test, "failed"));
    assert(chmod(external, 0700) == 0);
    assert(drives_verify("ext0", error, sizeof(error)));
    assert(drives_get(1, &d) && !strcmp(d.test, "passed"));
    assert(contents(downloads) == 0);
    write_file(keep, "download preexistente");
    assert(drives_verify("ext0", error, sizeof(error)));
    expect_file(keep, "download preexistente");
    assert(contents(downloads) == 1);
    // Installed app files must never be touched by own-folder verification.
    char user[1100], app[1100], pkg[1200];
    path(user, sizeof(user), "/user");
    path(app, sizeof(app), "/user/app");
    assert(mkdir(user, 0700) == 0 && mkdir(app, 0700) == 0);
    snprintf(pkg, sizeof(pkg), "%s/app.pkg", app);
    write_file(pkg, "aplicativo instalado");
    assert(drives_verify("ext0", error, sizeof(error)));
    expect_file(pkg, "aplicativo instalado");
    unlink(pkg);
    rmdir(app);
    rmdir(user);
    unlink(keep);
    rmdir(downloads);
    rmdir(owned);
    // A symlink named ps4dm must not redirect the probe outside the HD root.
    assert(symlink(base, owned) == 0);
    assert(!drives_verify("ext0", error, sizeof(error)));
    unlink(owned);
    char unexpected[1100];
    snprintf(unexpected, sizeof(unexpected), "%s/downloads", base);
    assert(access(unexpected, F_OK) != 0);
    // Replacing the mount path after opening it must fail before any mkdir.
    swap_on_open = 1;
    assert(!drives_verify("ext0", error, sizeof(error)));
    assert(strstr(error, "mount_changed"));
    assert(contents(external) == 0 && contents(old_root) == 0);
    rmdir(old_root);
    assert(drives_get(1, &d) && !strcmp(d.test, "not_run"));
    assert(drives_verify("ext0", error, sizeof(error)));
    rmdir(downloads);
    rmdir(owned);
    // A symlink at the mount path itself must also be rejected.
    rmdir(external);
    assert(symlink(base, external) == 0);
    assert(!drives_verify("ext0", error, sizeof(error)));
    unlink(external);
    jb_t b;
    jb_init(&b);
    drives_json(&b);
    assert(strstr(b.buf, "\"external_downloads_enabled\":false"));
    jb_free(&b);
    rmdir(base);
    puts("test_drives: read-only detection, missing/unverified mounts, permission refusal, private-folder "
         "IO/cleanup, existing-file protection, symlinks and mount replacement passed");
    return 0;
}
