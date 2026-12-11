#ifndef STORAGE_H
#define STORAGE_H

/* Before workers: keep a bounded SDK profile only if writing, space and the CA
 * store are all available. Otherwise restore the untouched original credentials. */
/* -1 means fatal context failure: do not start workers. */
int storage_prepare(const char *downloads, const char *state);

#endif
