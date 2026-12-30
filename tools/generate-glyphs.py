#!/usr/bin/env python3
"""Generate src/generated/glyph.h from open-source Noto fonts + coverage spec.

This intentionally never reads a checked-in glyph table or a system font.
Coverage comes from config/glyph-coverage.json (UI-string inventory) and the
font files are verified against fonts/font-manifest.json before use.
"""
from __future__ import annotations

import hashlib
import json
import re
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, __version__ as pillow_version

ROOT = Path(__file__).resolve().parent.parent
COVERAGE = ROOT / "config" / "glyph-coverage.json"
FONT_MANIFEST = ROOT / "fonts" / "font-manifest.json"
OUT = ROOT / "src" / "generated" / "glyph.h"
MANIFEST_OUT = ROOT / "src" / "generated" / "glyph-manifest.json"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from(">H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from(">I", data, offset)[0]


def cmap_codepoints(path: Path) -> set[int]:
    """Return Unicode scalar values mapped by the font's cmap subtables."""
    data = path.read_bytes()
    if data[:4] not in (b"OTTO", b"\x00\x01\x00\x00", b"ttcf"):
        raise SystemExit(f"{path}: not a supported OpenType/TrueType font")
    table_count = u16(data, 4)
    cmap_offset = None
    for i in range(table_count):
        p = 12 + 16 * i
        if data[p : p + 4] == b"cmap":
            cmap_offset = u32(data, p + 8)
            cmap_length = u32(data, p + 12)
            break
    if cmap_offset is None:
        raise SystemExit(f"{path}: no cmap table")
    end = cmap_offset + cmap_length
    subtables = u16(data, cmap_offset + 2)
    result: set[int] = set()
    for i in range(subtables):
        rec = cmap_offset + 4 + 8 * i
        rel = u32(data, rec + 4)
        off = cmap_offset + rel
        if off + 2 > end:
            continue
        fmt = u16(data, off)
        if fmt == 4:
            seg_count = u16(data, off + 6) // 2
            end_codes = off + 14
            start_codes = end_codes + 2 * seg_count + 2
            for seg in range(seg_count):
                last = u16(data, end_codes + 2 * seg)
                first = u16(data, start_codes + 2 * seg)
                if first != 0xFFFF:
                    result.update(range(first, last + 1))
        elif fmt == 12:
            groups = u32(data, off + 12)
            for g in range(groups):
                p = off + 16 + 12 * g
                first, last, glyph = struct.unpack_from(">III", data, p)
                if glyph != 0:
                    result.update(range(first, last + 1))
    return result


def main() -> int:
    spec = json.loads(COVERAGE.read_text(encoding="utf-8"))
    font_manifest = json.loads(FONT_MANIFEST.read_text(encoding="utf-8"))
    if spec.get("schema") != 1:
        raise SystemExit("unsupported coverage schema")
    available = {}
    seen_hashes = {}
    for role in ("regular", "bold"):
        entry = font_manifest["fonts"][role]
        path = ROOT / entry["file"]
        actual = sha256(path)
        if actual.lower() != entry["sha256"].lower():
            raise SystemExit(
                f"{path}: SHA-256 {actual} does not match font-manifest.json"
            )
        seen_hashes[role] = actual
        available[role] = (path, cmap_codepoints(path))
    size_config = {
        260: "regular",
        318: "regular",
        86: "regular",
        58: "bold",
        46: "bold",
        36: "regular",
        28: "regular",
    }
    if sorted(size_config) != sorted(int(k) for k in spec["charsBySize"]):
        raise SystemExit("coverage and font-size configuration differ")
    fonts = {}
    bitmaps = []
    glyph_rows = []
    manifest_sizes = {}
    for size in sorted(spec["charsBySize"], key=int):
        n = int(size)
        chars = sorted(set(spec["charsBySize"][size]), key=ord)
        role = size_config[n]
        path, cmap = available[role]
        missing = [ch for ch in chars if ord(ch) not in cmap]
        if missing:
            raise SystemExit(
                f"size {n}: font {path.name} lacks U+"
                + " U+".join(f"{ord(ch):04X}" for ch in missing)
            )
        if (role, n) not in fonts:
            fonts[(role, n)] = ImageFont.truetype(str(path), n)
        font = fonts[(role, n)]
        start_rows = len(bitmaps)
        glyph_start = len(glyph_rows)
        for ch in chars:
            width = round(font.getlength(ch))
            im = Image.new("L", (width + 30, n * 2))
            ImageDraw.Draw(im).text(
                (10, n), ch, fill=255, font=font, anchor="lm"
            )
            first = len(bitmaps)
            for y in range(im.height):
                row = im.crop((0, y, im.width, y + 1)).tobytes()
                for match in re.finditer(b"[\x80-\xff]+", row):
                    bitmaps.append(
                        (
                            match.start() - 10,
                            y - n,
                            match.end() - match.start(),
                            1,
                        )
                    )
            glyph_rows.append((n, ord(ch), width, first, len(bitmaps) - first))
        manifest_sizes[str(n)] = {
            "font": role,
            "required": len(chars),
            "glyphs": len(chars),
            "ink_rows": len(bitmaps) - start_rows,
            "first_glyph": glyph_start,
        }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    tmp = OUT.with_suffix(".h.tmp")
    with tmp.open("w", encoding="utf-8", newline="\n") as f:
        f.write(
            "/* Generated by tools/generate-glyphs.py from "
            "config/glyph-coverage.json.\n"
            " * Fonts: Noto Sans CJK SC Regular/Bold, SIL OFL 1.1.\n"
            " * Do not edit by hand. Rebuild with the pinned Pillow version. */\n"
        )
        f.write(
            "typedef struct{int size,code,width,offset,n;} Glyph; "
            "static const Rect ink[]={\n"
        )
        for row in bitmaps:
            f.write("{%d,%d,%d,%d},\n" % row)
        f.write("}; static const Glyph glyphs[]={\n")
        for row in glyph_rows:
            f.write("{%d,%d,%d,%d,%d},\n" % row)
        f.write("};\n")
    tmp.replace(OUT)
    manifest = {
        "schema": 1,
        "generator": "tools/generate-glyphs.py",
        "coverage": "config/glyph-coverage.json",
        "pillow": pillow_version,
        "fonts": {
            role: {
                "file": font_manifest["fonts"][role]["file"],
                "sha256": seen_hashes[role],
            }
            for role in ("regular", "bold")
        },
        "sizes": manifest_sizes,
        "glyph_count": len(glyph_rows),
        "ink_rows": len(bitmaps),
        "sha256": sha256(OUT),
    }
    MANIFEST_OUT.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    print(
        f"glyph.h: {len(glyph_rows)} glyphs, {len(bitmaps)} ink rows; "
        f"sizes={[(k, v['glyphs']) for k, v in manifest_sizes.items()]}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
