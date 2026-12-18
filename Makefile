CC_HOST ?= cc
BUILD := build/host
GEN := build/gen
CORE := src/folder_fixture.c src/file_browser.c src/apps.c src/diagnostics.c src/native_cleanup.c src/native_install.c src/installer.c src/install_backend.c src/pkg_http.c src/pkg_info.c src/install_probe.c src/util.c src/log.c src/json.c src/path.c src/ui_text.c src/http.c src/fs.c src/history.c src/settings.c src/resolve.c src/dl.c src/catalog.c src/list_import.c src/native_display.c src/drives.c src/drive_boot.c src/drive_runtime.c
HOST_FLAGS := -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -O1 -g -Isrc -I$(GEN)

.PHONY: all host test ps4 clean
all: host

$(GEN)/web_index.h: web/index.html tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ HTML_INDEX

$(GEN)/brand_logo.h: assets/brand/logo.png tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ BRAND_LOGO

$(GEN)/native_assets.h: assets/native-ui.bin tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ NATIVE_ASSETS

$(GEN)/certs_pem.h: certs/mozilla-roots.pem tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ CERTS_PEM

host: $(BUILD)/ps4dm
$(BUILD)/ps4dm: $(CORE) src/web.c src/main.c src/permissions.c src/storage.c $(wildcard src/*.h) $(GEN)/web_index.h $(GEN)/brand_logo.h
	@mkdir -p $(BUILD)
	$(CC_HOST) $(HOST_FLAGS) $(CORE) src/web.c src/main.c src/permissions.c src/storage.c -pthread -o $@

test: host $(GEN)/native_assets.h
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_FOLDER_NAV_FIXTURE -DPS4DM_TEST_FOLDER_FIXTURE src/folder_fixture.c src/json.c src/log.c tests/test_folder_fixture.c -pthread -Wl,--wrap=open,--wrap=write -o $(BUILD)/test_folder_fixture
	python3 tests/test_folder_fixture.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_FILE_BROWSER src/file_browser.c src/path.c src/util.c src/log.c src/json.c tests/test_file_browser.c -pthread -Wl,--wrap=open,--wrap=now_ms -o $(BUILD)/test_file_browser
	python3 tests/test_file_browser.py
	python3 tests/test_file_browser_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_APPS src/apps.c src/pkg_info.c src/json.c src/util.c src/log.c tests/test_apps.c -pthread -o $(BUILD)/test_apps
	python3 tests/test_apps.py
	$(CC_HOST) $(HOST_FLAGS) src/diagnostics.c src/json.c tests/test_diagnostics.c -o $(BUILD)/test_diagnostics
	$(BUILD)/test_diagnostics > $(BUILD)/test_diagnostics.log
	python3 tests/test_diagnostics_api.py
	$(CC_HOST) $(HOST_FLAGS) src/pkg_info.c src/json.c tests/test_pkg_info.c -o $(BUILD)/test_pkg_info
	python3 tests/test_pkg_info.py
	$(CC_HOST) $(HOST_FLAGS) -Itests -DPS4DM_TEST_INSTALL_PROBE src/install_probe.c src/json.c src/log.c tests/test_install_probe.c -pthread -o $(BUILD)/test_install_probe
	python3 tests/test_install_probe.py
	$(CC_HOST) $(HOST_FLAGS) -Itests -DPS4DM_TEST_INSTALL_PROBE src/install_probe.c src/json.c src/log.c tests/test_registry_probe.c -pthread -o $(BUILD)/test_registry_probe
	@for mode in normal query init missing load already_loaded term; do $(BUILD)/test_registry_probe $$mode || exit 1; done
	$(CC_HOST) $(HOST_FLAGS) -ffunction-sections -fdata-sections tests/test_installer_registry.c -pthread -Wl,--gc-sections -o $(BUILD)/test_installer_registry
	$(BUILD)/test_installer_registry
	$(CC_HOST) $(HOST_FLAGS) src/json.c src/http.c src/log.c tests/test_parse.c -pthread -o $(BUILD)/test_parse
	$(BUILD)/test_parse
	$(CC_HOST) $(HOST_FLAGS) src/http.c src/log.c src/resolve.c tests/test_resolve.c -pthread -o $(BUILD)/test_resolve
	$(BUILD)/test_resolve
	$(CC_HOST) $(HOST_FLAGS) src/util.c src/log.c src/json.c src/path.c src/fs.c tests/test_fs.c -pthread -o $(BUILD)/test_fs
	$(BUILD)/test_fs > $(BUILD)/test_fs.log
	@tail -1 $(BUILD)/test_fs.log
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH src/path.c tests/test_path.c -o $(BUILD)/test_path
	$(BUILD)/test_path
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH -DPS4DM_TEST_READLINK_DENIED src/path.c tests/test_path_denied.c -o $(BUILD)/test_path_denied
	$(BUILD)/test_path_denied
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH -DPS4DM_TEST_LSTAT_DENIED src/path.c tests/test_path_metadata.c -o $(BUILD)/test_path_metadata
	$(BUILD)/test_path_metadata
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH src/util.c src/log.c src/json.c src/path.c src/fs.c tests/test_fs.c -pthread -o $(BUILD)/test_fs_native_path
	$(BUILD)/test_fs_native_path > $(BUILD)/test_fs_native_path.log
	@tail -1 $(BUILD)/test_fs_native_path.log
	$(CC_HOST) $(HOST_FLAGS) $(CORE) tests/test_dl_local.c -pthread -o $(BUILD)/test_dl_local
	$(BUILD)/test_dl_local > $(BUILD)/test_dl_local.log
	@tail -1 $(BUILD)/test_dl_local.log
	$(CC_HOST) $(HOST_FLAGS) src/util.c src/log.c src/json.c src/path.c src/fs.c src/settings.c tests/test_settings.c -pthread -o $(BUILD)/test_settings
	$(BUILD)/test_settings
	python3 tests/test_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH $(CORE) src/web.c src/main.c src/permissions.c src/storage.c -pthread -o $(BUILD)/ps4dm_native_path
	PS4DM_TEST_BINARY="$(CURDIR)/$(BUILD)/ps4dm_native_path" python3 tests/test_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_PATH -DPS4DM_TEST_READLINK_DENIED -DPS4DM_TEST_LSTAT_DENIED $(CORE) src/web.c src/main.c src/permissions.c src/storage.c -pthread -o $(BUILD)/ps4dm_readlink_denied
	PS4DM_TEST_BINARY="$(CURDIR)/$(BUILD)/ps4dm_readlink_denied" python3 tests/test_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_GOLDHEN -Ithird_party/goldhen-sdk/include src/permissions.c src/path.c tests/test_permissions.c -o $(BUILD)/test_permissions
	$(BUILD)/test_permissions
	$(CC_HOST) $(HOST_FLAGS) src/storage.c src/path.c tests/test_storage.c -pthread -o $(BUILD)/test_storage
	$(BUILD)/test_storage

	$(CC_HOST) $(HOST_FLAGS) src/catalog.c src/json.c src/http.c src/log.c tests/test_catalog.c -pthread -o $(BUILD)/test_catalog
	$(BUILD)/test_catalog
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_UI -DPS4DM_TEST_FILE_BROWSER src/file_browser.c src/native_ui.c src/native_install.c src/native_cleanup.c src/drives.c src/drive_boot.c src/drive_runtime.c src/catalog.c src/util.c src/log.c src/json.c src/path.c src/fs.c src/http.c tests/test_native_ui.c -pthread -Wl,--wrap=drives_verify -o $(BUILD)/test_native_ui
	$(BUILD)/test_native_ui
	$(CC_HOST) $(HOST_FLAGS) -Itests -DPS4DM_TEST_NATIVE_DISPLAY src/native_display.c src/json.c tests/test_native_display.c -pthread -o $(BUILD)/test_native_display
	$(BUILD)/test_native_display

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVES src/drives.c src/drive_boot.c src/drive_runtime.c src/path.c src/json.c src/util.c src/log.c tests/test_drives.c -pthread -o $(BUILD)/test_drives
	$(BUILD)/test_drives

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVES -DPS4DM_TEST_DRIVE_VIEW src/drives.c src/drive_boot.c src/drive_runtime.c src/path.c src/json.c src/util.c src/log.c tests/test_drive_view.c -pthread -o $(BUILD)/test_drive_view
	$(BUILD)/test_drive_view

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_NATIVE_AT src/path.c tests/test_native_at.c -o $(BUILD)/test_native_at
	$(BUILD)/test_native_at

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_BOOT src/drive_boot.c tests/test_drive_boot.c -Wl,--wrap=open -o $(BUILD)/test_drive_boot
	$(BUILD)/test_drive_boot

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME src/drive_runtime.c src/http.c src/log.c src/util.c src/json.c tests/test_drive_runtime.c -pthread -Wl,--wrap=open -o $(BUILD)/test_drive_runtime
	python3 tests/test_drive_runtime.py

	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME -DPS4DM_TEST_WRAP_LSTAT $(CORE) src/web.c tests/test_drive_runtime_server.c -pthread -Wl,--wrap=lstat -o $(BUILD)/test_drive_runtime_server
	python3 tests/test_drive_runtime_api.py
	python3 tests/test_drive_queue_api.py
	PS4DM_DENY_EXTERNAL_LSTAT=1 python3 tests/test_drive_queue_api.py
	python3 tests/test_pkg_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME $(filter-out src/install_backend.c,$(CORE)) src/web.c tests/test_drive_runtime_server.c tests/install_backend_fake.c -pthread -o $(BUILD)/test_installer_server
	python3 tests/test_installer_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME -DPS4DM_TEST_TITLE_CONTROL $(filter-out src/install_backend.c,$(CORE)) src/web.c tests/test_drive_runtime_server.c tests/install_backend_fake.c -pthread -Wl,--wrap=now_ms -Wl,--wrap=thread_start -o $(BUILD)/test_title_cleanup_server
	python3 tests/test_title_cleanup.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME $(filter-out src/install_backend.c,$(CORE)) src/web.c tests/test_drive_runtime_server.c tests/install_backend_fake.c tests/accept_inherits_nonblock.c -pthread -Wl,--wrap=accept -o $(BUILD)/test_installer_nonblock
	PS4DM_INSTALLER_TEST_BINARY="$(CURDIR)/$(BUILD)/test_installer_nonblock" python3 tests/test_installer_api.py
	$(CC_HOST) $(HOST_FLAGS) -DPS4DM_TEST_DRIVE_RUNTIME -DPS4DM_TEST_WRAP_LSTAT -DPS4DM_TEST_CLEANUP_CONTROL $(CORE) src/web.c tests/test_drive_runtime_server.c -pthread -Wl,--wrap=lstat -Wl,--wrap=path_openat -Wl,--wrap=path_unlinkat -o $(BUILD)/test_native_cleanup_server
	python3 tests/test_native_cleanup_api.py
	PS4DM_DENY_EXTERNAL_LSTAT=1 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=22 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=38 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=13 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=2 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=1 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_AT_ERROR=22 PS4DM_TEST_INTERNAL_UNLINK_ERROR=1 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_UNLINK_ERROR=13 python3 tests/test_native_cleanup_api.py
	PS4DM_TEST_INTERNAL_UNLINK_ERROR=2 python3 tests/test_native_cleanup_api.py

	$(CC_HOST) $(HOST_FLAGS) src/list_import.c src/catalog.c src/json.c src/http.c src/util.c src/log.c tests/test_list_import.c -pthread -o $(BUILD)/test_list_import
	python3 tests/test_list_import.py

ps4: $(GEN)/web_index.h $(GEN)/certs_pem.h $(GEN)/brand_logo.h $(GEN)/native_assets.h
	python3 tools/build_ps4.py

clean:
	rm -rf build
