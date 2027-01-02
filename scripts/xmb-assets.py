#!/usr/bin/env python3
"""Copies RetroArch's Ozone menu and XMB Monochrome theme into a package, trimmed to what
RetroRSX uses. Ozone is the default menu (patch 0010); XMB stays selectable.

    scripts/xmb-assets.py ASSETS_SRC CORE_INFO_DIR CORES_TXT DEST
    scripts/xmb-assets.py split ASSETS ZIP

Keeps the menu's own icons, its font, and the system icons named after the databases
(playlist names) that the cores in cores.txt list in their info files: every active core,
so a core added later to the portable package still finds its icon. DEST becomes the
package's USRDIR/assets. The themes are CC BY 4.0 (COPYING); the fonts are M+ and, for
Ozone, Inter UI merged with M+ (their README.md files).

"split" moves what only the XMB menu uses out of a package's USRDIR/assets into ZIP (the
portable package; patch 0026 fetches the zip when XMB starts without its font): XMB's font
and its menu icons. The system icons stay, as the load-content animation shows them under
any menu, and so do the icons the notifications use and the button glyphs of Ozone's footer.
"""
import re
import shutil
import sys
from pathlib import Path

import zipfile

# xmb/monochrome/png icons the notifications (gfx_widgets.c, widgets/gfx_widget_volume.c)
# and the load-content animation's fallback use, under any menu
WIDGET_ICONS = {
    "menu_pause", "menu_frameskip", "menu_rewind", "resume", "menu_hourglass", "menu_check",
    "menu_add", "menu_exit", "menu_info", "menu_achievements", "menu_volume_max",
    "menu_volume_med", "menu_volume_min", "menu_volume_mute", "retroarch",
}


def split(assets, zip_path):
    theme = assets / "xmb" / "monochrome"
    # a system icon comes with a "-content" twin, the icon of the system's games
    systems = {i.stem.removesuffix("-content") for i in (theme / "png").glob("*-content.png")}
    # Ozone's footer reads the button glyphs from this folder on the PS3
    glyphs = {i.stem for i in (Path(__file__).resolve().parent.parent / "assets/button-glyphs/xmb").glob("*.png")}
    moved = [theme / "font.ttf"]
    for icon in sorted((theme / "png").glob("*.png")):
        name = icon.stem.removesuffix("-content")
        if name not in WIDGET_ICONS and name not in systems and name not in glyphs:
            moved.append(icon)
    zip_path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
        for f in moved:
            z.write(f, f.relative_to(assets).as_posix())
            f.unlink()
    print(f"XMB menu: {len(moved)} files moved to {zip_path.name} ({zip_path.stat().st_size // 1024} KB)")


if sys.argv[1] == "split":
    split(Path(sys.argv[2]), Path(sys.argv[3]))
    sys.exit(0)

src, info, cores_txt, dest = (Path(a) for a in sys.argv[1:5])
theme = src / "xmb" / "monochrome"

cores = {line.split()[2] for line in cores_txt.read_text().splitlines()
         if line.strip() and not line.startswith("#")}
databases = set()
# The external emulators' systems too (src/external-emulators)
infos = sorted((Path(__file__).resolve().parent.parent / "src/external-emulators/info").glob("*.info"))
for core in cores:
    # Our own info file for a core whose libretro side is in src/
    own = sorted((Path(__file__).resolve().parent.parent / "src").glob(f"*/{core}_libretro.info"))
    path = own[0] if own else info / f"{core}_libretro.info"
    if path.exists():
        infos.append(path)
for path in infos:
    match = re.search(r'^database\s*=\s*"([^"]*)"', path.read_text(), re.M)
    if match:
        databases.update(d.strip() for d in match.group(1).split("|") if d.strip())

def copy_icons(icons, out):
    """Copies the menu's own icons and the system icons of our databases; returns the count."""
    out.mkdir(parents=True)
    kept = 0
    for icon in sorted(icons.glob("*.png")):
        name = icon.stem.removesuffix("-content")
        # System icons are named "Maker - System"; everything else is the menu's own, and so is
        # the gamepad of Settings > Input and Controls.
        if " - " not in name or name in databases or name == "Libretro - Pad":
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
# Colour icons beside the games, over the white ones of both menus (assets/game-icons/README.md).
game_icons = Path(__file__).resolve().parent.parent / "assets" / "game-icons"
coloured = 0
for menu, icons in (("ozone", ozone / "png" / "icons"), ("xmb", out / "png")):
    for icon in sorted((game_icons / menu).glob("*.png")):
        target = icons / f"{icon.stem}-content.png"
        if target.exists():
            shutil.copy2(icon, target)
            coloured += 1
shutil.copy2(game_icons / "README.md", dest / "GAME-ICONS.md")
# The PS3 controller's button glyphs over the generic button icons (scripts/button-glyphs.py).
glyphs = 0
for menu, icons in (("ozone", ozone / "png" / "icons"), ("xmb", out / "png")):
    for icon in sorted((game_icons.parent / "button-glyphs" / menu).glob("*.png")):
        shutil.copy2(icon, icons / icon.name)
        glyphs += 1
for name in ("regular.ttf", "bold.ttf", "README.md"):
    shutil.copy2(ozone_src / name, ozone / name)
shutil.copy2(src / "COPYING", dest / "COPYING")
# RGUI's fonts for the languages that Latin-1 does not cover (RGUI goes to English without
# them), with the notes on where they come from. Not the Thai one: RGUI cannot draw Thai.
shutil.copytree(src / "rgui" / "font", dest / "rgui" / "font", ignore=shutil.ignore_patterns("*_tha*"))
# The menu's sounds (Settings, Audio, Menu Sounds; off by default), without the 1.2 MB music.
(dest / "sounds").mkdir()
for sound in sorted((src / "sounds").iterdir()):
    if sound.name != "bgm.ogg":
        shutil.copy2(sound, dest / "sounds" / sound.name)
print(f"XMB Monochrome: {kept} icons, Ozone: {ozone_kept} icons, {coloured} in colour, {glyphs} button glyphs, for {len(databases)} system databases")
