#ifndef APPS_H
#define APPS_H
#include "json.h"
#include "pkg_info.h"
#define APPS_MAX 128
#define APPS_ROOTS 3
typedef struct {int opened,error,entries,limited;} apps_root_t;
typedef struct {char title_id[10];int source,metadata_ok,error,duplicate,registration_checked,registered,registration_error;pkg_info_t package;} apps_entry_t;
/* Capture once before workers, in existing SDK-granted startup context. Read-only. */
void apps_capture(void);
int apps_count(void);
int apps_get(int index,apps_entry_t *out);
int apps_root(int index,apps_root_t *out);
void apps_json(jb_t *out);
typedef struct {int busy,total,unique,checked,recognized,absent,errors,term_error;char state[16],message[192];} apps_query_t;
int apps_query_start(char *err,size_t n);
void apps_query_snapshot(apps_query_t *out);
/* One coherent read of rows and registry summary; caller capacity >= APPS_MAX. */
int apps_snapshot(apps_entry_t *out,int capacity,apps_query_t *summary);
void apps_query_stop(void);
#ifdef PS4DM_TEST_APPS
void apps_test_capture(const char *const roots[APPS_ROOTS]);
#endif
#endif
