#include "folder_fixture.h"
#include "file_browser.h"
#include "dl.h"
#include "drives.h"
#include "drive_runtime.h"
#include "catalog.h"
#include "native_display.h"
#include "fs.h"
#include "history.h"
#include "http.h"
#include "log.h"
#include "permissions.h"
#include "apps.h"
#include "settings.h"
#include "storage.h"
#include "util.h"
#include "version.h"
#include "web.h"
#include "install_probe.h"
#include "installer.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef PS4DM_ORBIS
#include <orbis/NetCtl.h>
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>
#define PS4DM_STRINGIFY_VALUE(x) #x
#define PS4DM_STRINGIFY(x) PS4DM_STRINGIFY_VALUE(x)

/* This first message must not depend on the logger, filesystem or a worker thread. */
static void startup_notice(const char *message)
{
    OrbisNotificationRequest request = { .targetId = -1 };
    size_t i = 0;
    while (message[i] && i + 1 < sizeof(request.message)) {
        request.message[i] = message[i];
        i++;
    }
    sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
}
#endif

static volatile sig_atomic_t running = 1;

static void stop_signal(int sig)
{
    (void)sig;
    running = 0;
}

static void path_changed(const char *from, const char *to)
{
    history_path_changed(from, to);
    settings_path_changed(from, to);
}

int main(void)
{
#ifdef PS4DM_ORBIS
    startup_notice("PS4DM b" PS4DM_STRINGIFY(PSDM_BUILD) ": executavel iniciou");
#endif
    signal(SIGINT, stop_signal);
    signal(SIGTERM, stop_signal);
    signal(SIGPIPE, SIG_IGN);

#ifdef PS4DM_ORBIS
    /* These modules are system libraries, not files bundled from a Sony SDK. */
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NETCTL);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
    sceNetCtlInit();
    startup_notice("PS4DM b" PS4DM_STRINGIFY(PSDM_BUILD) ": inicializacao dos modulos executada");
    const char *root = "/data/ps4dm";
    const char *roots[] = { "/data/ps4dm/downloads" };
#else
    const char *root = getenv("PS4DM_HOME");
    if (!root || !root[0]) root = "/tmp/ps4dm";
    char download_root[FS_PATH_MAX];
    if (snprintf(download_root, sizeof(download_root), "%s/downloads", root) >= (int)sizeof(download_root)) return 1;
    const char *roots[] = { download_root };
#endif
    char state[FS_PATH_MAX], log_path[FS_PATH_MAX];
    if (snprintf(state, sizeof(state), "%s/state", root) >= (int)sizeof(state) ||
        snprintf(log_path, sizeof(log_path), "%s/ps4dm.txt", root) >= (int)sizeof(log_path)) return 1;
    if ((mkdir(root, 0755) != 0 && errno != EEXIST) ||
        (mkdir(roots[0], 0755) != 0 && errno != EEXIST) ||
        (mkdir(state, 0700) != 0 && errno != EEXIST)) {
        notify_ps5("PS4 Download Manager: sem acesso a pasta de dados");
        return 1;
    }
    log_init(log_path);
#ifdef PS4DM_ORBIS
    startup_notice("PS4DM b" PS4DM_STRINGIFY(PSDM_BUILD) ": pasta de dados pronta");
#endif
    log_thread_name("main");
    log_line("%s %s test build %d", PSDM_NAME, PSDM_VERSION, PSDM_BUILD);
    /* The system trust store must be initialized with application credentials.
     * No download workers exist while the later storage context is selected. */
    log_line("main: initializing network trust before storage permissions");
    if (!http_init()) {
        notify_ps5("PS4 Download Manager: falha ao iniciar rede e certificados. Consulte o log");
        log_close();
        return 1;
    }
    drives_init(roots[0]);
    int storage_ok = storage_prepare(roots[0], state);
    if (storage_ok<0) {
        notify_ps5("Caramelo PKG: falha no contexto de inicializacao; aplicativo encerrado");
        drive_runtime_stop();
        permissions_stop();log_close();return 1;
    }
    if (!storage_ok)
        log_line("main: storage write check failed; consult storage diagnostics before downloading");
#ifndef PS4DM_ORBIS
    apps_capture();
#endif
    folder_fixture_internal(roots[0]);
    file_browser_capture_internal(roots[0]);
    http_log_trust_context("after storage permissions");
    fs_set_roots(roots, 1);
    /* External bootstrap completed before profile selection. No namespace or
     * credential transitions are allowed during application worker execution. */
    fs_set_busy_check(dl_busy_path);
    fs_set_changed(path_changed);
    settings_init(state);
    catalog_init(state);
    history_init(state);
    if (!dl_init(state)) {
        notify_ps5("PS4 Download Manager: falha ao iniciar downloads. Consulte o log");
        drive_runtime_stop();
        permissions_stop();
        log_close();
        return 1;
    }
    /* Read-only startup association; readers start only after this snapshot is sealed. */
    jb_t browser_queue;jb_init(&browser_queue);jb_printf(&browser_queue,"{");
    dl_state_json(&browser_queue);jb_printf(&browser_queue,"}");
    if(!browser_queue.failed)file_browser_classify_queue(browser_queue.buf);
    jb_free(&browser_queue);
    installer_init(state);
    if (!web_init(PSDM_PORT, log_path)) {
        dl_stop();
        notify_ps5("PS4 Download Manager: porta 8130 indisponivel");
        drive_runtime_stop();
        permissions_stop();
        log_close();
        return 1;
    }
    char ip[64] = "";
    if (local_ipv4(ip, sizeof(ip))) notify_ps5("PS4 Download Manager: http://%s:%d", ip, PSDM_PORT);
    else notify_ps5("PS4 Download Manager: porta 8130. Verifique o IP do console");
    char ui_address[128];
    snprintf(ui_address, sizeof(ui_address), "http://%s:%d", ip[0] ? ip : "IP-do-console", PSDM_PORT);
#ifdef PS4DM_ORBIS
    if (!native_display_init(roots[0], ui_address))
        notify_ps5("Caramelo PKG: video nao iniciou. Consulte native_ui na API e o log");
    else notify_ps5("Caramelo PKG: interface nativa iniciada. Use o direcional e X");
#else
    (void)ui_address;
#endif
    long long last = now_ms();
    while (running && !web_exit_requested()) {
#ifdef PS4DM_ORBIS
        native_display_tick();
        sleep_ms(16);
#else
        sleep_ms(250);
#endif
        long long now = now_ms();
        if (now - last > 3000) log_line("main: execution interrupted for %lld ms", now - last);
        last = now;
    }
    native_display_stop();
    web_cleanup();
    apps_query_stop();
    installer_shutdown();
    install_probe_stop();
    dl_stop();
    fs_stop();
    drive_runtime_stop();
    permissions_stop();
    log_line("main: queue saved, stopped");
    log_close();
    return 0;
}
