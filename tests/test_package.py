#!/usr/bin/env python3
"""Reject known classes of launch packaging errors using real build outputs."""
import contextlib
import importlib.util
import io
from pathlib import Path
import shutil
import struct
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("validate_ps4", ROOT / "tools/validate_ps4.py")
validator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(validator)


def check(oelf, stage):
    with contextlib.redirect_stdout(io.StringIO()):
        validator.validate(oelf, stage)


def rejected(oelf, stage, fragment):
    try:
        check(oelf, stage)
    except ValueError as error:
        assert fragment in str(error), str(error)
        return
    raise AssertionError("Malformed launch package was accepted")


def main():
    for build in (ROOT / "build/ps4", ROOT / "build/ps4-boot-probe"):
        check(build / "ps4dm.oelf", build / "package")
    original = ROOT / "build/ps4"
    with tempfile.TemporaryDirectory(prefix="ps4dm-package-test-") as directory:
        work = Path(directory)
        stage = work / "package"
        shutil.copytree(original / "package", stage)
        oelf = work / "app.oelf"
        shutil.copy2(original / "ps4dm.oelf", oelf)
        manifest = stage / "pkg.gp4"
        saved = manifest.read_bytes()
        for missing in ("sce_sys/about/right.sprx", "sce_module/libc.prx", "sce_module/libSceFios2.prx"):
            manifest.write_bytes(saved)
            tree = ET.parse(manifest)
            files = tree.getroot().find("files")
            for element in list(files):
                if element.attrib["targ_path"] == missing:
                    files.remove(element)
            tree.write(manifest)
            rejected(oelf, stage, f"Required package file missing: {missing}")
        manifest.write_bytes(saved)
        data = bytearray(oelf.read_bytes())
        struct.pack_into("<Q", data, 24, 0xDEADBEEF)
        oelf.write_bytes(data)
        rejected(oelf, stage, "Entrypoint is outside executable memory")
        shutil.copy2(original / "ps4dm.oelf", oelf)
        data = bytearray((stage / "eboot.bin").read_bytes())
        count = struct.unpack_from("<H", data, 24)[0]
        struct.pack_into("<Q", data, 32 + 32 * count + 24, 0xDEADBEEF)
        (stage / "eboot.bin").write_bytes(data)
        rejected(oelf, stage, "SELF and OELF program headers do not match")
    print("test_package: manager and probe accepted; missing runtime, invalid entrypoint and mismatched SELF rejected")


if __name__ == "__main__":
    main()
