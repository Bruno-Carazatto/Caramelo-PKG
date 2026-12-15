#ifndef CATALOG_H
#define CATALOG_H
#include "http.h"
#include "json.h"
#define CATALOG_MAX 200
#define CATALOG_NAME 128
typedef struct
{
    char url[HTTP_URL_MAX];
    char name[CATALOG_NAME];
} catalog_entry_t;
void catalog_init(const char *state_dir);
int catalog_count(void);
int catalog_get(int index, catalog_entry_t *out);
/* Atomic append/deduplicate; every entry must validate before persistence. */
int catalog_import(const char *body, char *err, size_t n);
int catalog_add(const char *url, const char *name, char *err, size_t n);
/* Compare full URL/name under the catalog lock, never a stale row index.
 * These operations only persist catalog.json; downloads/files/apps are untouched. */
int catalog_rename_checked(const catalog_entry_t *expected, const char *name, char *err, size_t n);
int catalog_remove_checked(const catalog_entry_t *expected, char *err, size_t n);
void catalog_json(jb_t *b);
#endif
