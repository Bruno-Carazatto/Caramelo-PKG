#!/usr/bin/env python3
"""Bundle corresponding project source and generate distribution checksums."""
import hashlib
import re
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / "dist"
DIST.mkdir(exist_ok=True)
version_header = (ROOT / "src/version.h").read_text()
version = re.search(r'#define PSDM_VERSION "([^"]+)"', version_header).group(1)
build = re.search(r'#define PSDM_BUILD (\d+)', version_header).group(1)
label = f"Caramelo-PKG-{version}-b{build}"
archive = DIST / f"{label}-source.zip"
files = [ROOT / p for p in ("README.md", "LICENSE", "Makefile", ".gitignore")]
for folder in ("src", "web", "certs", "assets", "tools", "tests", "docs", "licenses", "third_party"):
    files.extend(p for p in (ROOT / folder).rglob("*")
                 if p.is_file() and "__pycache__" not in p.parts and p.suffix != ".pyc")
with ZipFile(archive, "w", ZIP_DEFLATED) as bundle:
    for path in sorted(files):
        bundle.write(path, Path(label) / path.relative_to(ROOT))
with ZipFile(archive) as bundle:
    assert bundle.testzip() is None
lines = []
for path in sorted(DIST.glob("*")):
    if path.suffix in (".pkg", ".zip"):
        digest = hashlib.sha256()
        with path.open("rb") as source:
            for block in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(block)
        lines.append(f"{digest.hexdigest()}  {path.name}\n")
(DIST / "SHA256SUMS").write_text("".join(lines))
print(archive)
