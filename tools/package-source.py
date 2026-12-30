"""Create a deterministic candidate source ZIP from the explicit whitelist.

The whitelist is a candidate prepared for Codex audit, not a substitute for the
independent public-release approval required by the V36 roadmap.
"""
from pathlib import Path
import struct
import zipfile

from source_set import ROOT, WHITELIST, candidate_files, load_whitelist, sha256_file

name = "Kindle-Desk-V36-source-candidate"
zip_path = ROOT / "build" / f"{name}.zip"
spec = load_whitelist()
files = candidate_files()
if not files:
    raise SystemExit("empty source candidate")
if "src/generated/glyph.h" in files or "build/clock" in files:
    raise SystemExit("generated/public-output file leaked into source candidate")
if "src/core/../generated/glyph.h" in files:
    raise SystemExit("generated path leaked into source candidate")
zip_path.parent.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for rel in files:
        mode = 0o755 if rel.endswith(".sh") else 0o644
        info = zipfile.ZipInfo(rel, date_time=(1980, 1, 1, 0, 0, 0))
        info.create_system = 3
        info.external_attr = (0o100000 | mode) << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, (ROOT / rel).read_bytes())
with zipfile.ZipFile(zip_path) as z:
    if z.testzip() is not None:
        raise SystemExit("source zip CRC failure")
    if z.namelist() != files:
        raise SystemExit("source zip entry order differs from whitelist")
    for rel in files:
        if z.read(rel) != (ROOT / rel).read_bytes():
            raise SystemExit(f"source zip bytes differ: {rel}")
manifest = [
    f"{sha256_file(ROOT / rel)}  {rel}  ({(ROOT / rel).stat().st_size} bytes)"
    for rel in files
]
zip_sha = sha256_file(zip_path)
(ROOT / "build" / "V36-source-files.txt").write_text(
    "\n".join(manifest) + "\n", encoding="utf-8"
)
(ROOT / "build" / "V36-source.sha256").write_text(
    f"{zip_sha}  build/{zip_path.name}  ({zip_path.stat().st_size} bytes)\n",
    encoding="utf-8",
)
print(f"source candidate: {len(files)} files, {zip_path.stat().st_size} bytes, SHA-256 {zip_sha}")
