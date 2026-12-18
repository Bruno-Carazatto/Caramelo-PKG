#ifndef APPS_H
#define APPS_H
#include "json.h"
#include "pkg_info.h"
#define APPS_MAX 128
#define APPS_ROOTS 3
typedef struct {int opened,error,entries,limited;} apps_root_t;
typedef struct {char title_id[10];int source,metadata_ok,error,duplicate;pkg_info_t package;} apps_entry_t;
/* Capture once before workers, in existing SDK-granted startup context. Read-only. */
void apps_capture(void);
int apps_count(void);
int apps_get(int index,apps_entry_t *out);
int apps_root(int index,apps_root_t *out);
void apps_json(jb_t *out);
#ifdef PS4DM_TEST_APPS
void apps_test_capture(const char *const roots[APPS_ROOTS]);
#endif
#endif
