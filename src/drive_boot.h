#ifndef DRIVE_BOOT_H
#define DRIVE_BOOT_H

typedef struct {
    int attempted, passed, error;
    char stage[40];
} drive_boot_result_t;

/* Absolute fixed paths only, during SDK-controlled startup before workers.
 * Provisioning creates the private top dir under granted credentials, assigning only
 * that newly created dir to the original UID/GID. The original-ID phase validates
 * it, creates its own downloads child, and tests writing with original
 * POSIX IDs and a temporary global file view; it is not runtime authorization.
 * Neither function changes cwd, root, credentials or exposes a caller path. */
int drive_boot_provision(unsigned owner, unsigned group);
int drive_boot_prepare(void);
void drive_boot_get(unsigned index, drive_boot_result_t *out);
#endif
