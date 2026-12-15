#ifndef LIST_IMPORT_H
#define LIST_IMPORT_H
#include "catalog.h"
#define LIST_IMPORT_LIMIT 65536
#define LIST_IMPORT_ROWS 5
enum {LIST_IDLE,LIST_FETCHING,LIST_PREVIEW,LIST_DONE,LIST_ERROR,LIST_CANCELLING};
typedef struct {
    int state,busy,added,duplicates,total,bytes,first,visible;
    char names[LIST_IMPORT_ROWS][CATALOG_NAME];
    char links[LIST_IMPORT_ROWS][256];
    char message[192];
} list_import_view_t;
int list_import_start(const char *url,char *err,size_t n);
void list_import_cancel(void);
void list_import_snapshot(list_import_view_t *out,int first);
int list_import_confirm(char *err,size_t n);
#endif
