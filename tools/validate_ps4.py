#!/usr/bin/env python3
"""Validate the launchable ELF layout and required package files before packing.

These checks complement pkg_validate; neither proves the app boots on a PS4.
"""
from pathlib import Path
import re
import struct
import sys
import xml.etree.ElementTree as ET


def elf_headers(data):
    if data[:7] != b"\x7fELF\x02\x01\x01":
        raise ValueError("Expected a little-endian ELF64 image")
    header = struct.unpack_from("<16sHHIQQQIHHHHHH", data)
    if header[1] != 0xFE10 or header[2] != 62:
        raise ValueError("Expected an Orbis x86-64 executable")
    phoff, phsize, phcount = header[5], header[9], header[10]
    if phsize != 56 or phoff + phsize * phcount > len(data):
        raise ValueError("Invalid ELF program header table")
    return header[4], [struct.unpack_from("<IIQQQQQQ", data, phoff + phsize * i) for i in range(phcount)]


def validate(oelf, stage):
    required = {"eboot.bin", "sce_sys/param.sfo", "sce_sys/icon0.png", "sce_sys/about/right.sprx",
                "sce_module/libc.prx", "sce_module/libSceFios2.prx"}
    manifest = ET.parse(stage / "pkg.gp4").getroot()
    included = {node.attrib["targ_path"] for node in manifest.findall("./files/file")}
    for name in sorted(required):
        if name not in included or not (stage / name).is_file():
            raise ValueError(f"Required package file missing: {name}")
    content_id = manifest.find("./volume/package").attrib["content_id"]
    if not re.fullmatch(r"[A-Z]{2}\d{4}-[A-Z]{4}\d{5}_\d{2}-[A-Z0-9]{16}", content_id):
        raise ValueError(f"Invalid Content ID: {content_id}")

    data = oelf.read_bytes()
    entry, headers = elf_headers(data)
    loads = sorted((h for h in headers if h[0] in (1, 0x61000010)), key=lambda h: h[3])
    for h in loads:
        _, _, offset, vaddr, _, filesz, memsz, alignment = h
        if filesz > memsz or offset + filesz > len(data):
            raise ValueError("Loadable segment exceeds its memory or input file")
        if alignment != 0x4000 or offset % alignment != vaddr % alignment:
            raise ValueError("Loadable segment is not aligned to PS4 pages")
    for previous, current in zip(loads, loads[1:]):
        if previous[3] + previous[6] > current[3]:
            raise ValueError("Overlapping Orbis loadable segments")
    if not any(h[0] == 1 and h[1] & 1 and h[3] <= entry < h[3] + h[6] for h in loads):
        raise ValueError("Entrypoint is outside executable memory")
    process = next((h for h in headers if h[0] == 0x61000001), None)
    if process is None or data[process[2] + 8:process[2] + 12] != b"ORBI":
        raise ValueError("Missing or invalid Orbis process parameters")

    self_data = (stage / "eboot.bin").read_bytes()
    if self_data[:4] != b"O\x15=\x1d":
        raise ValueError("eboot.bin is not a SELF executable")
    segment_count = struct.unpack_from("<H", self_data, 24)[0]
    elf_offset = 32 + 32 * segment_count
    self_entry, self_headers = elf_headers(self_data[elf_offset:])
    if self_entry != entry or self_headers != headers:
        raise ValueError("SELF and OELF program headers do not match")
    print(f"Launch structure OK: {len(loads)} mapped segments, entry {entry:#x}, sample runtime modules included")


if __name__ == "__main__":
    try:
        validate(Path(sys.argv[1]), Path(sys.argv[2]))
    except (ValueError, OSError, ET.ParseError, struct.error) as error:
        sys.exit(f"PS4 launch structure rejected: {error}")
