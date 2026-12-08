#include "catalog.h"
#include "dl.h"
#include "drives.h"
#include "fs.h"
#include "json.h"
#include "native_ui.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int adds, pauses, resumes;
static const char *state = "running";
int dl_add(const char *url, const char *dir, const char *name, int conns, int insecure,
           const http_opts_t *opts, char *err, size_t n)
{
    (void)name;
    (void)opts;
    (void)err;
    (void)n;
    assert(!strcmp(url, "https://example.com/renderer-test.pkg"));
    assert(strstr(dir, "native-ui-test"));
    assert(conns == 8 && !insecure);
    adds++;
    return 7;
}
int dl_pause(int id)
{
    assert(id == 7);
    pauses++;
    state = "paused";
    return 1;
}
int dl_resume(int id)
{
    assert(id == 7);
    resumes++;
    state = "running";
    return 1;
}
int dl_retry(int id, int insecure)
{
    (void)id;
    (void)insecure;
    return 0;
}
void dl_state_json(jb_t *b)
{
    jb_printf(b, "\"downloads\":[");
    if (adds)
        jb_printf(b,
                  "{\"id\":7,\"name\":\"Pacote de teste do "
                  "renderizador\",\"state\":\"%s\",\"done\":2048,\"size\":4096}",
                  state);
    jb_printf(b, "]");
}
static uint32_t *memory;
static void draw(const char *name)
{
    native_ui_draw(memory + 1);
    assert(memory[0] == 0x1234abcd && memory[NATIVE_WIDTH * NATIVE_HEIGHT + 1] == 0x1234abcd);
    char file[160];
    snprintf(file, sizeof(file), "build/screenshots/native-%s.ppm", name);
    FILE *f = fopen(file, "wb");
    assert(f);
    fprintf(f, "P6\n%d %d\n255\n", NATIVE_WIDTH, NATIVE_HEIGHT);
    for (int i = 0; i < NATIVE_WIDTH * NATIVE_HEIGHT; i++)
    {
        uint32_t px = memory[i + 1];
        unsigned char rgb[] = {px >> 16, px >> 8, px};
        fwrite(rgb, 1, 3, f);
    }
    assert(!fclose(f));
}
int main(void)
{
    assert(mkdir("build/screenshots", 0755) == 0 || errno == EEXIST);
    char path[] = "/tmp/native-ui-test.XXXXXX";
    assert(mkdtemp(path));
    const char *roots[] = {path};
    fs_set_roots(roots, 1);
    catalog_init(path);
    drives_init(path);
    memory = calloc(NATIVE_WIDTH * NATIVE_HEIGHT + 2, sizeof(*memory));
    assert(memory);
    memory[0] = memory[NATIVE_WIDTH * NATIVE_HEIGHT + 1] = 0x1234abcd;
    assert(native_ui_init(path, "http://192.0.2.10:8130"));
    draw("inicio-vazio");
    native_ui_input(UI_OPTIONS);
    draw("armazenamento");
    native_ui_input(UI_SQUARE);
    native_ui_input(UI_CIRCLE);
    native_ui_input(UI_DOWN);
    native_ui_input(UI_CROSS);
    draw("teclado");
    native_ui_input(UI_OPTIONS);
    assert(catalog_count() == 0 && adds == 0);
    native_ui_input(UI_CIRCLE);
    char err[192] = "";
    assert(catalog_add("https://example.com/renderer-test.pkg", "Teste do renderizador", err, sizeof(err)));
    assert(native_ui_init(path, "http://192.0.2.10:8130"));
    native_ui_input(UI_DOWN);
    draw("inicio-catalogo");
    native_ui_input(UI_CROSS);
    draw("confirmacao");
    assert(adds == 0);
    native_ui_input(UI_CIRCLE);
    assert(adds == 0);
    native_ui_input(UI_CROSS);
    native_ui_input(UI_CROSS);
    assert(adds == 1 && native_ui_page() == 2);
    draw("downloads");
    native_ui_input(UI_CROSS);
    assert(pauses == 1);
    draw("pausado");
    native_ui_input(UI_CROSS);
    assert(resumes == 1);
    native_ui_input(UI_L1);
    assert(native_ui_page() == 1);
    draw("arquivos");
    native_ui_input(UI_R1);
    native_ui_input(UI_R1);
    assert(native_ui_page() == 3);
    draw("configuracoes");
    // Long untrusted names and URLs must not write past the framebuffer.
    char longname[128];
    memset(longname, 'M', 127);
    longname[127] = 0;
    assert(catalog_add("https://example.com/long.pkg", longname, err, sizeof(err)));
    native_ui_input(UI_R1);
    native_ui_input(UI_DOWN);
    native_ui_input(UI_RIGHT);
    draw("nome-longo");
    free(memory);
    char file[1024];
    snprintf(file, sizeof(file), "%s/catalog.json", path);
    unlink(file);
    rmdir(path);
    puts("test_native_ui: real CPU rendering, frame bounds, keyboard validation, confirmation, strict TLS, "
         "queue actions and menu passed");
    return 0;
}
