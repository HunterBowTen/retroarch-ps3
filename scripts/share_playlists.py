#!/usr/bin/env python3
"""Fills RetroRSX system playlists on a computer from a PS3 Net Server share.

    scripts/share_playlists.py --templates DIR --share DIR --server HOST --out DIR
                               [--only NAME ...] [--dry-run]

The templates are USRDIR/defaults/playlists/*.lpl (from scripts/playlists.py). The
share is the local path ps3netsrv exports (with Roms/ and PSXISO/); each template's
system is looked up as Roms/<stem>, or PSXISO for Sony - PlayStation. Only systems
with matching games get a filled .lpl, with ps3net://<server>/... paths and the
same entries RetroArch's Refresh Playlist would make.
"""
import argparse
import json
import sys
import zipfile
from pathlib import Path, PurePosixPath


def m3u_files(path):
    """Local files listed by an m3u, relative to the m3u's folder."""
    listed = set()
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    for line in text.splitlines():
        line = line.strip()
        if line:
            listed.add((path.parent / line).resolve())
    return listed


def scan_folder(folder, share, server, header):
    exts = {ext.strip().lower() for ext in str(header.get("scan_file_exts", "")).split("|")
            if ext.strip()}
    recursive = bool(header.get("scan_search_recursively"))
    archives = bool(header.get("scan_search_archives"))
    base = f"ps3net://{server}/"
    files = sorted(folder.rglob("*")) if recursive else sorted(folder.iterdir())
    candidates = []
    for path in files:
        if not path.is_file():
            continue
        suffix = path.suffix.lower().lstrip(".")
        url = base + path.relative_to(share).as_posix()
        if archives and suffix == "zip":
            try:
                with zipfile.ZipFile(path) as archive:
                    for name in archive.namelist():
                        if name.endswith("/"):
                            continue
                        member_ext = PurePosixPath(name).suffix.lower().lstrip(".")
                        if member_ext in exts:
                            candidates.append(({
                                "path": f"{url}#{name}",
                                "label": PurePosixPath(name).stem,
                            }, None))
            except (zipfile.BadZipFile, OSError) as exc:
                print(f"warning: skipping unreadable zip {path}: {exc}", file=sys.stderr)
        elif archives and suffix == "7z":
            print(f"warning: skipping 7z archive {path} (only zip archives are read)",
                  file=sys.stderr)
        elif suffix in exts:
            candidates.append(({
                "path": url,
                "label": path.stem,
            }, path.resolve()))
    if "m3u" in exts:
        listed = set()
        for entry, source in candidates:
            if source is not None and source.suffix.lower() == ".m3u":
                listed |= m3u_files(source)
        candidates = [(entry, source) for entry, source in candidates
                      if source is None or source not in listed]
    candidates.sort(key=lambda pair: (pair[0]["label"].casefold(), pair[0]["label"],
                                      pair[0]["path"]))
    return [entry for entry, _ in candidates]


def find_folder(share, stem):
    folder = share / "Roms" / stem
    if folder.is_dir() and any(folder.iterdir()):
        return folder, None
    reason = f"folder is empty: {folder}" if folder.is_dir() else f"no folder: {folder}"
    if stem == "Sony - PlayStation":
        alias = share / "PSXISO"
        if alias.is_dir() and any(alias.iterdir()):
            return alias, None
        reason += " and no PSXISO folder"
    return None, reason


def fill_playlist(header, stem, folder, share, server):
    items = []
    for entry in scan_folder(folder, share, server, header):
        items.append({
            "path": entry["path"],
            "label": entry["label"],
            "core_path": "DETECT",
            "core_name": "DETECT",
            "crc32": "00000000|crc",
            "db_name": f"{stem}.lpl",
        })
    url = f"ps3net://{server}/{folder.relative_to(share).as_posix()}"
    playlist = {}
    for key, value in header.items():
        if key == "scan_content_dir":
            value = url
        elif key == "items":
            value = items
        playlist[key] = value
    if "scan_content_dir" not in playlist:
        playlist["scan_content_dir"] = url
    if "items" not in playlist:
        playlist["items"] = items
    return playlist, items


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--templates", required=True, help="folder of starter .lpl playlists")
    parser.add_argument("--share", required=True, help="local path ps3netsrv exports")
    parser.add_argument("--server", required=True, help="ps3net host in the URLs")
    parser.add_argument("--out", required=True, help="folder to write filled .lpl files")
    parser.add_argument("--only", action="append", default=[], metavar="NAME",
                        help="playlist stem to fill (repeatable or comma-separated)")
    parser.add_argument("--dry-run", action="store_true", help="print the plan, write nothing")
    args = parser.parse_args()

    templates_dir = Path(args.templates)
    if not templates_dir.is_dir():
        sys.exit(f"share_playlists.py: no templates folder: {templates_dir}")
    share = Path(args.share).resolve()
    out = Path(args.out)
    only = {name.strip() for chunk in args.only for name in chunk.split(",") if name.strip()}
    templates = sorted(templates_dir.glob("*.lpl"))
    if only:
        unknown = only - {template.stem for template in templates}
        for name in sorted(unknown):
            print(f"skip {name}: no template")
        templates = [template for template in templates if template.stem in only]
    if not args.dry_run:
        out.mkdir(parents=True, exist_ok=True)

    filled = skipped = 0
    for template in templates:
        stem = template.stem
        header = json.loads(template.read_text(encoding="utf-8"))
        folder, reason = find_folder(share, stem)
        if folder is None:
            print(f"skip {stem}: {reason}")
            skipped += 1
            continue
        playlist, items = fill_playlist(header, stem, folder, share, args.server)
        if not items:
            print(f"skip {stem}: no matching games in {folder}")
            skipped += 1
            continue
        dest = out / f"{stem}.lpl"
        if args.dry_run:
            print(f"{stem}: {len(items)} entries (dry run, would write {dest})")
            for item in items:
                print(f"  {item['label']} -> {item['path']}")
        else:
            dest.write_text(json.dumps(playlist, indent=2) + "\n", encoding="utf-8")
            print(f"{stem}: {len(items)} entries -> {dest}")
        filled += 1
    print(f"{filled} playlists filled, {skipped} skipped")


if __name__ == "__main__":
    main()
