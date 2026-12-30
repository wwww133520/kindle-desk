"""Deterministically stage and zip the V36 ARM candidate. No Kindle access.

The zip contains only new V36 entries under documents/. It never includes
V35, V34.x, user data, caches, logs, keys or pairing codes.
"""
from pathlib import Path
import hashlib
import shutil
import struct
import zipfile

root = Path(__file__).resolve().parent.parent
name = "Kindle-Desk-V36-ARM-candidate"
stage = root / "build" / name
zip_path = root / "build" / f"{name}.zip"
files = [
    ("documents/kindle_desk36.sh", 0o755, root / "documents/kindle_desk36.sh"),
    ("documents/desk36/clock", 0o755, root / "documents/desk36/clock"),
    ("documents/desk36/power.sh", 0o755, root / "documents/desk36/power.sh"),
    ("documents/desk36/LICENSE.txt", 0o644, root / "LICENSE.txt"),
    ("documents/desk36/THIRD-PARTY-NOTICES.txt", 0o644, root / "THIRD_PARTY_NOTICES.md"),
    ("documents/desk36/licenses/OFL-1.1.txt", 0o644, root / "fonts/LICENSE.txt"),
]


def elf32_arm_static(data: bytes) -> bool:
    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
        return False
    if struct.unpack_from("<H", data, 18)[0] != 40 or struct.unpack_from("<H", data, 16)[0] != 2:
        return False
    phoff = struct.unpack_from("<I", data, 28)[0]
    phentsize = struct.unpack_from("<H", data, 42)[0]
    phnum = struct.unpack_from("<H", data, 44)[0]
    if phentsize < 32 or phoff + phentsize * phnum > len(data):
        return False
    return all(struct.unpack_from("<I", data, phoff + i * phentsize)[0] not in (2, 3) for i in range(phnum))


if stage.exists():
    shutil.rmtree(stage)
for rel, mode, src in files:
    dst = stage / rel
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)
    dst.chmod(mode)
for rel, _, _ in files:
    if rel.endswith("/clock"):
        continue
    b = (stage / rel).read_bytes()
    if b"\r" in b:
        raise SystemExit(f"CR found in a package text file: {rel}")
if not elf32_arm_static((stage / "documents/desk36/clock").read_bytes()):
    raise SystemExit("documents/desk36/clock is not a static ELF32 ARM executable")
if b"KD32_NOW" in (stage / "documents/desk36/clock").read_bytes():
    raise SystemExit("ARM candidate contains the test clock hook")

with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for rel, mode, _ in files:
        info = zipfile.ZipInfo(rel, date_time=(1980, 1, 1, 0, 0, 0))
        info.create_system = 3
        info.external_attr = (0o100000 | mode) << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, (stage / rel).read_bytes())

with zipfile.ZipFile(zip_path) as z:
    if z.testzip() is not None:
        raise SystemExit("zip CRC failure")
    if z.namelist() != [f for f, _, _ in files]:
        raise SystemExit("unexpected zip entries")
    for rel, _, _ in files:
        if z.read(rel) != (stage / rel).read_bytes():
            raise SystemExit(f"zip bytes differ: {rel}")

manifest = []
for rel, _, _ in files:
    b = (stage / rel).read_bytes()
    manifest.append(f"{hashlib.sha256(b).hexdigest().upper()}  {rel}  ({len(b)} bytes)")
zb = zip_path.read_bytes()
manifest.append(
    f"{hashlib.sha256(zb).hexdigest().upper()}  build/{zip_path.name}  ({len(zb)} bytes)"
)
(root / "build" / "V36-ARM.sha256").write_text("\n".join(manifest) + "\n", encoding="utf-8")
print("\n".join(manifest))
