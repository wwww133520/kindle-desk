"""Shared, explicit candidate-source allow-list for V36 packaging/audit."""
from pathlib import Path
import fnmatch
import hashlib
import json

ROOT = Path(__file__).resolve().parent.parent
WHITELIST = ROOT / "tools" / "source-whitelist.json"
TEXT_EXTENSIONS = {
    ".md", ".txt", ".json", ".cjs", ".mjs", ".py", ".ps1", ".sh", ".html",
    ".h", ".c", ".gitignore", ".yml", ".yaml",
}


def load_whitelist():
    return json.loads(WHITELIST.read_text(encoding="utf-8"))


def is_excluded(path: str, patterns) -> bool:
    for pattern in patterns:
        if fnmatch.fnmatchcase(path, pattern):
            return True
        if pattern.endswith("/**") and (path == pattern[:-3] or path.startswith(pattern[:-2])):
            return True
    return False


def candidate_files():
    spec = load_whitelist()
    found = set()
    for name in spec["includeFiles"]:
        p = ROOT / name
        if p.exists():
            found.add(name)
    for directory in spec["includeRoots"]:
        base = ROOT / directory
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file():
                found.add(p.relative_to(ROOT).as_posix())
    out = []
    for rel in sorted(found):
        ext = Path(rel).suffix.lower()
        if is_excluded(rel, spec["exclude"]):
            continue
        if ext in spec["denyExtensions"]:
            raise SystemExit(f"deny-listed extension in source candidate: {rel}")
        out.append(rel)
    for name, digest in spec.get("reviewedAssets", {}).items():
        p = ROOT / name
        if p.parent != ROOT / "assets" or p.is_symlink() or p.suffix not in {".svg", ".png"} or sha256_file(p) != digest.upper():
            raise SystemExit("Unverified asset: " + name)
        out.append(name)
    return sorted(out)


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def is_text(rel: str) -> bool:
    return Path(rel).suffix.lower() in TEXT_EXTENSIONS or Path(rel).name in {".gitignore"}
