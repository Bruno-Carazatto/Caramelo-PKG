#!/usr/bin/env python3
"""Build a PS4 test application with the public OpenOrbis toolchain."""
import os
import argparse
import re
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
SDK = Path(os.environ.get("OO_PS4_TOOLCHAIN", "/opt/OpenOrbis/PS4Toolchain"))
BUILD = ROOT / "build/ps4"
STAGE = BUILD / "package"
DIST = ROOT / "dist"
TITLE_ID = "PSDM00004"
CONTENT_ID = f"IV0000-{TITLE_ID}_00-PS4DOWNLOADMGR00"


def run(args, cwd=ROOT):
    print("+", " ".join(str(a) for a in args), flush=True)
    subprocess.run([str(a) for a in args], cwd=cwd, check=True)


def main():
    global BUILD, STAGE, TITLE_ID, CONTENT_ID
    parser = argparse.ArgumentParser(description=__doc__)
    modes=parser.add_mutually_exclusive_group()
    modes.add_argument("--native-install-fixture",action="store_true",help="Build a distinct notification-only native-controller installation test")
    modes.add_argument("--install-fixture",action="store_true",help="Build a separate notification-only installation test homebrew")
    modes.add_argument("--cancel-install-fixture",action="store_true",help="Build a distinct notification-only cancellation fixture with 512 MiB of inert data")
    modes.add_argument("--large-install-fixture",action="store_true",help="Build a distinct notification-only installation fixture with 5 GiB of inert data")
    modes.add_argument("--diagnostic", action="store_true", help="Build only the launch notification probe")
    modes.add_argument("--folder-navigation-fixture",action="store_true",help="Build full app with explicit startup creation of isolated own subfolder fixture")
    args = parser.parse_args()
    fixture=args.install_fixture or args.native_install_fixture or args.cancel_install_fixture or args.large_install_fixture
    minimal=args.diagnostic or fixture
    version_header = (ROOT / "src/version.h").read_text()
    version = re.search(r'#define PSDM_VERSION "([^"]+)"', version_header).group(1)
    build_number = int(re.search(r'#define PSDM_BUILD (\d+)', version_header).group(1))
    if args.diagnostic:
        BUILD = ROOT / "build/ps4-boot-probe"
        STAGE = BUILD / "package"
        TITLE_ID = "PSDM00005"
        CONTENT_ID = f"IV0000-{TITLE_ID}_00-PS4DMBOOTPROBE00"
    if args.install_fixture:
        BUILD=ROOT / "build/ps4-install-fixture"
        STAGE=BUILD / "package"
        TITLE_ID="CRML00001"
        CONTENT_ID=f"IV0000-{TITLE_ID}_00-CARAMELONOTIFY01"
    if args.native_install_fixture:
        BUILD=ROOT / "build/ps4-native-install-fixture"
        STAGE=BUILD / "package"
        TITLE_ID="CRML00002"
        CONTENT_ID=f"IV0000-{TITLE_ID}_00-CARAMELONATIVE01"
    if args.cancel_install_fixture:
        BUILD=ROOT / "build/ps4-cancel-install-fixture"
        STAGE=BUILD / "package"
        TITLE_ID="CRML00003"
        CONTENT_ID=f"IV0000-{TITLE_ID}_00-CARAMELOCANCEL01"
    if args.large_install_fixture:
        BUILD=ROOT / "build/ps4-large-install-fixture"
        STAGE=BUILD / "package"
        TITLE_ID="CRML00004"
        CONTENT_ID=f"IV0000-{TITLE_ID}_00-CARAMELO5GIB0001"
    label = f"PS4DM Boot Probe b{build_number}" if args.diagnostic else f"Caramelo PKG Test b{build_number}"
    if args.install_fixture:label="Caramelo - Teste de instalacao"
    if args.native_install_fixture:label="Caramelo - Teste do controle"
    if args.cancel_install_fixture:label="Caramelo - Teste de cancelamento"
    if args.large_install_fixture:label="Caramelo - Teste PKG 5 GiB"
    if args.folder_navigation_fixture:label=f"Caramelo PKG Test b{build_number} - Pastas"
    sfo_version = "1.00" if fixture else "0.02" if args.diagnostic else "0.65"
    if not (SDK / "lib/crt1.o").is_file():
        sys.exit("OpenOrbis ausente. Defina OO_PS4_TOOLCHAIN para a toolchain extraida.")
    cc = os.environ.get("CC_PS4", "clang")
    ld = os.environ.get("LD_PS4", "ld.lld")
    for tool in (cc, ld):
        if not shutil.which(tool):
            sys.exit(f"Ferramenta ausente: {tool}")
    os.environ.setdefault("DOTNET_BUNDLE_EXTRACT_BASE_DIR", str(BUILD / "dotnet"))
    os.environ.setdefault("DOTNET_SYSTEM_GLOBALIZATION_INVARIANT", "1")
    STAGE.mkdir(parents=True, exist_ok=True)
    (STAGE / "sce_sys").mkdir(exist_ok=True)
    DIST.mkdir(exist_ok=True)
    sources = ["boot_probe"] if minimal else "folder_fixture file_browser apps diagnostics native_cleanup native_install installer install_backend pkg_http pkg_info install_probe util log json ui_text http path fs history settings resolve dl web main permissions storage catalog list_import native_ui native_display drives drive_boot drive_runtime".split()
    objects = []
    abi_flags = [] if minimal else ["-include", ROOT / "src/orbis_abi.h"]
    if args.folder_navigation_fixture:abi_flags += ["-DPS4DM_FOLDER_NAV_FIXTURE"]
    if fixture:abi_flags += ["-DPS4DM_INSTALL_FIXTURE"]
    if args.native_install_fixture:abi_flags += ["-DPS4DM_NATIVE_INSTALL_FIXTURE"]
    if args.cancel_install_fixture:abi_flags += ["-DPS4DM_CANCEL_INSTALL_FIXTURE"]
    if args.large_install_fixture:abi_flags += ["-DPS4DM_LARGE_INSTALL_FIXTURE"]
    for name in sources:
        obj = BUILD / f"{name}.o"
        run([cc, "--target=x86_64-pc-freebsd12-elf", "-fPIC", "-funwind-tables", "-std=c11",
             "-D_DEFAULT_SOURCE", "-DPS4DM_ORBIS", "-Wall", "-Wextra", "-Werror", "-O2",
             "-isysroot", SDK, "-isystem", SDK / "include", "-Isrc", "-Ibuild/gen",
             "-Ithird_party/goldhen-sdk/include", *abi_flags, "-c", f"src/{name}.c", "-o", obj])
        objects.append(obj)
    if not minimal:
        obj = BUILD / "goldhen_syscall.o"
        run([cc, "--target=x86_64-pc-freebsd12-elf", "-fPIC", "-Wall", "-Wextra", "-Werror", "-O2",
             "-isysroot", SDK, "-isystem", SDK / "include", "-Ithird_party/goldhen-sdk/include", "-c",
             ROOT / "third_party/goldhen-sdk/source/Syscall.c", "-o", obj])
        objects.append(obj)
    elf = BUILD / "ps4dm.elf"
    libraries = ["-lc", "-lkernel"]
    if not minimal:
        libraries += ["-lSceNet", "-lSceNetCtl", "-lSceHttp", "-lSceSsl", "-lSceSysmodule", "-lSceVideoOut", "-lScePad", "-lSceUserService"]
    run([ld, "-m", "elf_x86_64", "-pie", "--script", SDK / "link.x", "--eh-frame-hdr",
         "-L", SDK / "lib", SDK / "lib/crt1.o", *objects, *libraries, "-o", elf])
    run([SDK / "bin/linux/create-fself", f"-in={elf}", f"-out={BUILD / 'ps4dm.oelf'}",
         "--eboot", STAGE / "eboot.bin", "--paid", "0x3800000000000011"])
    pkgtool = Path(os.environ.get("PS4DM_PKGTOOL", str(SDK / "bin/linux/PkgTool.Core")))
    sfo = STAGE / "sce_sys/param.sfo"
    run([pkgtool, "sfo_new", sfo])
    entries = {
        "APP_TYPE": ("Integer", 4, "1"), "APP_VER": ("Utf8", 8, sfo_version),
        "ATTRIBUTE": ("Integer", 4, "0"), "CATEGORY": ("Utf8", 4, "gd"),
        "CONTENT_ID": ("Utf8", 48, CONTENT_ID), "DOWNLOAD_DATA_SIZE": ("Integer", 4, "0"),
        "SYSTEM_VER": ("Integer", 4, "0"), "TITLE": ("Utf8", 128, label),
        "TITLE_ID": ("Utf8", 12, TITLE_ID), "VERSION": ("Utf8", 8, sfo_version),
    }
    for key, (kind, size, value) in entries.items():
        run([pkgtool, "sfo_setentry", sfo, key, "--type", kind, "--maxsize", size, "--value", value])
    shutil.copy2(ROOT / "assets/icon0.png", STAGE / "sce_sys/icon0.png")
    right_module = SDK / "samples/hello_world/sce_sys/about/right.sprx"
    if not right_module.is_file():
        sys.exit(f"Modulo do exemplo OpenOrbis ausente: {right_module}")
    (STAGE / "sce_sys/about").mkdir(exist_ok=True)
    shutil.copy2(right_module, STAGE / "sce_sys/about/right.sprx")
    # Match the official sample's complete runtime, including its startup stubs.
    (STAGE / "sce_module").mkdir(exist_ok=True)
    for module in ("libc.prx", "libSceFios2.prx"):
        source = SDK / "samples/hello_world/sce_module" / module
        if not source.is_file():
            sys.exit(f"Modulo de runtime OpenOrbis ausente: {source}")
        shutil.copy2(source, STAGE / "sce_module" / module)
    shutil.copy2(ROOT / "LICENSE", STAGE / "sce_sys/license.txt")
    (STAGE / "sce_sys/third-party.txt").write_text(
        (ROOT / "docs/THIRD_PARTY.md").read_text() + "\n\n" +
        (ROOT / "licenses/musl-COPYRIGHT").read_text() + "\n\n" +
        (ROOT / "third_party/goldhen-sdk/LICENSE").read_text() + "\n\n" +
        (ROOT / "licenses/DejaVu-fonts.txt").read_text(), encoding="utf-8")
    package_files="eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx sce_sys/license.txt sce_sys/third-party.txt"
    if args.cancel_install_fixture:
        # Sparse, inert input: used only to give the physical controller test a
        # cancellation window. The launch-only executable never reads this file.
        payload=STAGE / "cancel-test-data.bin"
        with payload.open("wb") as f:f.truncate(512*1024*1024)
        package_files += " cancel-test-data.bin"
    if args.large_install_fixture:
        # Cross the 32-bit file-offset boundary without adding application behavior.
        # The notification-only executable never opens this inert sparse input.
        payload=STAGE / "large-test-data.bin"
        with payload.open("wb") as f:f.truncate(5*1024*1024*1024)
        package_files += " large-test-data.bin"
    run([SDK / "bin/linux/create-gp4", "-out", "pkg.gp4", f"--content-id={CONTENT_ID}",
         "--files", package_files], cwd=STAGE)
    run([sys.executable, ROOT / "tools/validate_ps4.py", BUILD / "ps4dm.oelf", STAGE])
    run([pkgtool, "pkg_build", "pkg.gp4", DIST], cwd=STAGE)
    generated = DIST / f"{CONTENT_ID}.pkg"
    if not generated.is_file():
        sys.exit("O empacotador terminou sem gerar o PKG esperado.")
    output = DIST / (f"PS4DM-Boot-Probe-b{build_number}.pkg" if args.diagnostic else
                     f"Caramelo-PKG-{version}-b{build_number}-test.pkg")
    if args.install_fixture:output=DIST / "Caramelo-Install-Test-1.00.pkg"
    if args.native_install_fixture:output=DIST / "Caramelo-Native-Install-Test-1.00.pkg"
    if args.cancel_install_fixture:output=DIST / "Caramelo-Cancel-Install-Test-1.00.pkg"
    if args.large_install_fixture:output=DIST / "Caramelo-Large-Install-Test-1.00.pkg"
    generated.replace(output)
    run([pkgtool, "pkg_validate", output])
    print(f"PKG de teste: {output}. Compatibilidade no console ainda precisa ser validada.")


if __name__ == "__main__":
    main()
