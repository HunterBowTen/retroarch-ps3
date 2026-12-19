#!/usr/bin/env python3
"""Copies RetroArch's XMB Monochrome theme into a package, trimmed to what RetroRSX uses.

    scripts/xmb-assets.py ASSETS_SRC CORE_INFO_DIR CORES_TXT DEST

Keeps the menu's own icons, its font, and the system icons named after the databases
(playlist names) that the cores in cores.txt list in their info files: every active core,
so a core added later to the portable package still finds its icon. DEST becomes the
package's USRDIR/assets. The theme is CC BY 4.0 (COPYING); its font is M+ (README.md).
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

out = dest / "xmb" / "monochrome"
shutil.rmtree(dest, ignore_errors=True)
(out / "png").mkdir(parents=True)
kept = 0
for icon in sorted((theme / "png").glob("*.png")):
    name = icon.stem.removesuffix("-content")
    # System icons are named "Maker - System"; everything else is the menu's own.
    if " - " not in name or name in databases:
        shutil.copy2(icon, out / "png" / icon.name)
        kept += 1
for name in ("font.ttf", "README.md"):
    shutil.copy2(theme / name, out / name)
shutil.copy2(src / "COPYING", dest / "COPYING")
# The menu's sounds (Settings, Audio, Menu Sounds; off by default), without the 1.2 MB music.
(dest / "sounds").mkdir()
for sound in sorted((src / "sounds").iterdir()):
    if sound.name != "bgm.ogg":
        shutil.copy2(sound, dest / "sounds" / sound.name)
print(f"XMB Monochrome: {kept} icons for {len(databases)} system databases")
