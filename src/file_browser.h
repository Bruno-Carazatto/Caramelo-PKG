#ifndef FILE_BROWSER_H
#define FILE_BROWSER_H
#include "json.h"
#include <stddef.h>
#define FB_ROOTS 3
#define FB_NODES 2048
#define FB_DEPTH 8
/* Immutable startup metadata only; no file contents or runtime filesystem access. */
enum { FB_UNKNOWN,FB_DIRECTORY,FB_FILE,FB_LINK,FB_OTHER };
enum { FB_GROUP_NONE,FB_GROUP_QUEUE,FB_GROUP_AUXILIARY,FB_GROUP_OTHER,FB_GROUP_AMBIGUOUS };
typedef struct {int parent,type,error,scanned,limited,group,queue_id;long long size;char name[256];} fb_entry_t;
typedef struct {int captured,available,error,limited,count,examined;} fb_root_t;
void file_browser_capture_internal(const char *path);
void file_browser_capture_extended(void);
int file_browser_root(int slot,fb_root_t *out);
int file_browser_get(int slot,int id,fb_entry_t *out);
int file_browser_list(int slot,int parent,int *ids,int capacity);
int file_browser_relative(int slot,int id,char *out,size_t n);
/* Startup-only path association from a read-only in-memory queue JSON; no file access. */
int file_browser_classify_queue(const char *json);
void file_browser_json(jb_t *out);
#ifdef PS4DM_TEST_FILE_BROWSER
void file_browser_test_capture(const char *const paths[FB_ROOTS]);
#endif
#endif
