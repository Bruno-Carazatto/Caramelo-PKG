#include "catalog.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void)
{
    char dir[] = "/tmp/catalog-test.XXXXXX", file[1024], err[192] = "";
    assert(mkdtemp(dir));
    snprintf(file, sizeof(file), "%s/catalog.json", dir);
    catalog_init(dir);
    assert(catalog_count() == 0);
    assert(catalog_add("https://example.com/file.pkg", "Arquivo próprio", err, sizeof(err)));
    assert(catalog_count() == 1);
    assert(catalog_add("https://example.com/file.pkg", "Outro nome", err, sizeof(err)));
    assert(catalog_count() == 1);
    catalog_init(dir);
    catalog_entry_t e;
    assert(catalog_get(0, &e) && !strcmp(e.name, "Arquivo próprio"));
    const char *invalid[] = {
        NULL,
        "{}",
        "{\"items\":[{\"url\":\"https://example.com/good.pkg\"},{\"url\":\"javascript:x\"}]}",
        "{\"items\":[{\"url\":\"https://x\"} invalid]}",
        "{\"items\":[{\"url\":\"https://x\"},]}",
        "{\"items\":[",
        "{\"items\":[]} trailing"};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(*invalid); i++)
    {
        assert(!catalog_import(invalid[i], err, sizeof(err)));
        assert(catalog_count() == 1);
    }
    assert(!catalog_add("https://user:password@example.com/x", "", err, sizeof(err)));
    assert(!catalog_add("https://example.com/x\r\nHeader:x", "", err, sizeof(err)));
    assert(!catalog_add("file:///data/secret", "", err, sizeof(err)));
    jb_t b;
    jb_init(&b);
    jb_printf(&b, "{\"items\":[");
    for (int i = 0; i < 199; i++)
        jb_printf(&b, "%s{\"url\":\"https://example.com/%d.pkg\"}", i ? "," : "", i);
    jb_printf(&b, "]}");
    assert(catalog_import(b.buf, err, sizeof(err)) && catalog_count() == 200);
    jb_free(&b);
    assert(!catalog_add("https://example.com/overflow.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 200);
    catalog_init(dir);
    assert(catalog_count() == 200);
    assert(!catalog_get(200, &e));
    // A failed write must not alter the in-memory view or the previously saved file.
    char tmp[1040];
    snprintf(tmp, sizeof(tmp), "%s.tmp", file);
    assert(mkdir(tmp, 0700) == 0);
    assert(!catalog_add("https://example.com/file.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 200);
    rmdir(tmp);
    FILE *f = fopen(file, "wb");
    assert(f);
    fputs("broken existing data", f);
    fclose(f);
    catalog_init(dir);
    assert(!catalog_add("https://example.com/no-overwrite.pkg", "", err, sizeof(err)));
    char saved[40] = {0};
    f = fopen(file, "rb");
    assert(f);
    assert(fread(saved, 1, sizeof(saved) - 1, f) > 0);
    fclose(f);
    assert(!strcmp(saved, "broken existing data"));
    unlink(file);
    rmdir(dir);
    char absent[1024];
    snprintf(absent, sizeof(absent), "%s/missing", dir);
    catalog_init(absent);
    assert(!catalog_add("https://example.com/no-write.pkg", "", err, sizeof(err)));
    assert(catalog_count() == 0);
    puts("test_catalog: persistence, deduplication, invalid batch rollback, malformed input, URL validation, "
         "capacity, write refusal and corrupt-file preservation passed");
    return 0;
}
