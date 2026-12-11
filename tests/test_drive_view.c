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

static int mount_view = -1, view_refused, duplicate_refused, retained = -1, absent_at_start;
int permissions_dup_extended_root(unsigned index)
{
    assert(index < 2);
    if (retained >= 0 && index == 0) return dup(retained);
    errno=absent_at_start ? ENOENT : ENXIO; return -1;
}
int permissions_open_extended(unsigned index)
{
    assert(index < 2);
    if (view_refused)
    {
        errno = view_refused == 2 ? EINVAL : EACCES;
        return -1;
    }
    return openat(mount_view, index ? "ext1" : "ext0", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK);
}
int permissions_dup_mount_view(void)
{
    if (duplicate_refused)
    {
        errno = EACCES;
        return -1;
    }
    return dup(mount_view);
}
void drives_test_event(const char *stage)
{
    (void)stage;
}
static int count_files(const char *path)
{
    DIR *d = opendir(path);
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
    char tmp[] = "/tmp/drive-view-test.XXXXXX";
    assert(mkdtemp(tmp));
    char actual[1024], invisible[1024], owned[1200], downloads[1200];
    snprintf(actual, sizeof(actual), "%s/ext0", tmp);
    assert(mkdir(actual, 0700) == 0);
    mount_view = open(tmp, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(mount_view >= 0);
    snprintf(invisible, sizeof(invisible), "%s/application-view-ext0", tmp);
    drives_init(tmp);
    drives_test_configure(1, invisible, 1);
    drive_info_t d;
    char err[192] = "";
    assert(drives_get(1, &d) && d.mounted && d.path_error == ENOENT && d.view_error == 0 &&
           !strcmp(d.access_view, "preserved_mount"));
    assert(count_files(actual) == 0);
    assert(drives_verify("ext0", err, sizeof(err)));
    snprintf(owned, sizeof(owned), "%s/ps4dm", actual);
    snprintf(downloads, sizeof(downloads), "%s/ps4dm/downloads", actual);
    assert(count_files(downloads) == 0 &&
           access(invisible, F_OK) != 0); // no fallback folder in the application namespace
    assert(drives_get(1, &d) && !strcmp(d.test, "passed"));
    view_refused = 1;
    assert(drives_get(1, &d) && !d.mounted && d.path_error == ENOENT && d.view_error == EACCES &&
           !strcmp(d.status, "permission_denied"));
    assert(!drives_verify("ext0", err, sizeof(err)));
    retained = open(actual, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(retained >= 0);
    assert(drives_get(1, &d) && d.free >= 0 && !strcmp(d.access_view, "preserved_root") &&
           !strcmp(d.status,"diagnostic_only") && strcmp(d.test,"passed"));
    assert(!drives_verify("ext0", err, sizeof(err)));
    assert(drives_get(1, &d) && !strcmp(d.test_stage,"diagnostic_only") && d.test_error==ENOTSUP);
    assert(count_files(downloads)==0);
    close(retained);retained=-1;
    view_refused = 2; absent_at_start = 1;
    assert(drives_get(1, &d) && !d.present && !d.mounted && d.view_error==EINVAL &&
           d.path_error==ENOENT && d.error==ENOENT && !strcmp(d.status,"not_detected_at_start"));
    assert(!drives_verify("ext0",err,sizeof(err)) && strstr(err,"nao detectado ao abrir"));
    view_refused = 1;
    assert(drives_get(1,&d) && !strcmp(d.status,"permission_denied"));
    absent_at_start = 0;
    view_refused = 0;
    duplicate_refused = 1;
    assert(drives_get(1, &d) && !d.mounted && !strcmp(d.stage, "parent_open"));
    duplicate_refused = 0;
    rmdir(downloads);
    rmdir(owned);
    retained = open(actual, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(retained >= 0);
    view_refused = 1;
    assert(!drives_verify("ext0", err, sizeof(err)) && count_files(actual) == 0);
    assert(strstr(err,"escrita durante o uso ainda nao validada"));
    rmdir(actual);
    assert(!drives_verify("ext0", err, sizeof(err)) && count_files(tmp) == 0);
    close(retained);retained=-1;view_refused=0;
    assert(drives_get(1, &d) && !d.mounted &&
           strcmp(d.test, "passed") != 0); // removed drive is not ready because an old descriptor worked
    assert(symlink(tmp, actual) == 0);
    assert(drives_get(1, &d) && !d.mounted);
    unlink(actual);
    close(mount_view);
    rmdir(tmp);
    puts("test_drive_view: sandbox-path ENOENT, fixed preserved view, private-folder IO, permission/dup "
         "refusal, removal and symlink rejection passed");
    return 0;
}
