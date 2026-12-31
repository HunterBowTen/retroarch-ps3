"""Pack a staged PS3 application and reject a truncated file list."""
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


def large_pkg(commit):
    # PSL1GHT silently stops after 1024 entries. Grow the global table only.
    # Each recursive call has two stack arrays sized for a single directory.
    cache = Path(__file__).resolve().parents[1] / "build/pkg-tool" / commit
    cache.mkdir(parents=True, exist_ok=True)
    local = Path(os.environ["PS3DEV"]).parent / "src/PSL1GHT/tools/sfo_pkg"
    for name, expected in {
        "pkg.c": "a497d8cdfc7817f1f30522fc747f45566818375680d4fbc184f720cb781fb9f0",
        "sha1.c": "7f6f0dce7f5e7bb96f0d06b8a2113131fca564782f9154e2189dabf6654492fe",
        "sha1.h": "0d673e29a9cd2a2206bf808e154f80fb5fbf1c3aa0e39ead574b02dda9104b06",
    }.items():
        target = cache / name
        if not target.exists():
            if (local / name).is_file():
                shutil.copyfile(local / name, target)
            else:
                url = f"https://raw.githubusercontent.com/ps3dev/PSL1GHT/{commit}/tools/sfo_pkg/{name}"
                target.write_bytes(subprocess.check_output(["curl", "-fsSL", "--retry", "3", url]))
        if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            target.unlink()
            sys.exit(f"Unexpected PSL1GHT {name} for the package tool")
    source = (cache / "pkg.c").read_text()
    source = source.replace("#define MAX_FILES 1024", "#define MAX_FILES 4096")
    for table in ("files_list", "dirs_list"):
        source = source.replace(f"{table}[MAX_FILES]", f"{table}[1024]")
    (cache / "large.c").write_text(source)
    subprocess.run(["cc", "-O2", "large.c", "sha1.c", "-o", "pkg"], cwd=cache, check=True)
    return cache / "pkg"


def pack(stage, dest, content_id, commit):
    expected = set()
    for folder, dirs, files in os.walk(stage):
        dirs[:] = [name for name in dirs if not name.startswith(".")]
        names = dirs + [name for name in files if not name.startswith(".")]
        if len(names) > 1024:
            sys.exit(f"Too many entries in {folder}")
        for name in names:
            path = Path(folder) / name
            if len(os.fsencode(path)) >= 512:
                sys.exit(f"Path too long for pkg: {path}")
            expected.add(str(path.relative_to(stage)))
    if not expected or len(expected) > 4096:
        sys.exit(f"Invalid package entry count: {len(expected)}")
    tool = large_pkg(commit) if len(expected) > 1024 else "pkg"
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        output = Path(tmp) / dest.name
        subprocess.run([tool, "--contentid", content_id, str(stage) + "/", output], check=True)
        listing = subprocess.check_output([tool, "-l", output], text=True)
        actual = set(re.findall(r"^\s*[^:\n]+:[+-]\s*\d+: (.+)$", listing, re.M))
        if actual != expected:
            sys.exit(f"Package contents differ: {sorted(expected ^ actual)[:10]}")
        output.replace(dest)
    print(f"Verified {len(expected)} entries in {dest.name}")


if __name__ == "__main__":
    pack(Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], sys.argv[4])
