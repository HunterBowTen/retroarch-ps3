#!/usr/bin/env python3
"""Copies RetroArch's Ozone menu and XMB Monochrome theme into a package, trimmed to what
RetroRSX uses. Ozone is the default menu (patch 0010); XMB stays selectable.

    scripts/xmb-assets.py ASSETS_SRC CORE_INFO_DIR CORES_TXT DEST

Keeps the menu's own icons, its font, and the system icons named after the databases
(playlist names) that the cores in cores.txt list in their info files: every active core,
so a core added later to the portable package still finds its icon. DEST becomes the
package's USRDIR/assets. The themes are CC BY 4.0 (COPYING); the fonts are M+ and, for
Ozone, Inter UI merged with M+ (their README.md files).
"""
import re
import shutil
import sys
from pathlib import Path

src, info, cores_txt, dest = (Path(a) for a in sys.argv[1:5])
theme = src / "xmb" / "monochrome"

cores = {line.split()[2] for line in cores_txt.read_text().splitlines()
         if line.strip() and not line.startswith("#")}
databases = set()
for core in cores:
    path = info / f"{core}_libretro.info"
    if not path.exists():
        continue
    match = re.search(r'^database\s*=\s*"([^"]*)"', path.read_text(), re.M)
    if match:
        databases.update(d.strip() for d in match.group(1).split("|") if d.strip())

def copy_icons(icons, out):
    """Copies the menu's own icons and the system icons of our databases; returns the count."""
    out.mkdir(parents=True)
    kept = 0
    for icon in sorted(icons.glob("*.png")):
        name = icon.stem.removesuffix("-content")
        # System icons are named "Maker - System"; everything else is the menu's own.
        if " - " not in name or name in databases:
            shutil.copy2(icon, out / icon.name)
            kept += 1
    return kept


out = dest / "xmb" / "monochrome"
shutil.rmtree(dest, ignore_errors=True)
kept = copy_icons(theme / "png", out / "png")
for name in ("font.ttf", "README.md"):
    shutil.copy2(theme / name, out / name)
# Ozone: its fonts, cursors and switches for every colour theme, and its icons trimmed as above.
ozone_src, ozone = src / "ozone", dest / "ozone"
shutil.copytree(ozone_src / "png", ozone / "png", ignore=shutil.ignore_patterns("icons"))
ozone_kept = copy_icons(ozone_src / "png" / "icons", ozone / "png" / "icons")
for name in ("regular.ttf", "bold.ttf", "README.md"):
    shutil.copy2(ozone_src / name, ozone / name)
shutil.copy2(src / "COPYING", dest / "COPYING")
# The menu's sounds (Settings, Audio, Menu Sounds; off by default), without the 1.2 MB music.
(dest / "sounds").mkdir()
for sound in sorted((src / "sounds").iterdir()):
    if sound.name != "bgm.ogg":
        shutil.copy2(sound, dest / "sounds" / sound.name)
print(f"XMB Monochrome: {kept} icons, Ozone: {ozone_kept} icons, for {len(databases)} system databases")
