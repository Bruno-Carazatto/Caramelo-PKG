#ifndef FOLDER_FIXTURE_H
#define FOLDER_FIXTURE_H
#include "json.h"
#define FOLDER_FIXTURE_NAME "Caramelo-Teste-Pastas-b56-8c2f"
/* Explicit fixture build only. Startup-only, fixed private test tree; no runtime write API. */
void folder_fixture_internal(const char *downloads);
void folder_fixture_extended(void);
void folder_fixture_json(jb_t *out);
#ifdef PS4DM_TEST_FOLDER_FIXTURE
void folder_fixture_test_prepare(int slot,const char *downloads);
#endif
#endif
