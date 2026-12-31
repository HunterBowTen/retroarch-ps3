#!/usr/bin/env python3
"""Checks the staged full and portable packages after `scripts/build.sh --all --portable`.

What a PS3 reads from each package: PARAM.SFO's title, ID, version and category, the XMB art, the
launcher and the menu's icons and font. Run from anywhere; needs the toolchain's `sfo` on PATH.
"""
import ast
import json
import re
import subprocess
import sys
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENV = dict(re.findall(r"^(\w+)=(.*)$", (ROOT / "versions.env").read_text(), re.M))
failures = []


def check(condition, message):
    if not condition:
        failures.append(message)


def app_ver(version):
    major, minor, patch = (int(x) for x in version.split("."))
    return f"{major}{minor}.{patch:02d}"


def sfo(path):
    out = subprocess.run(["sfo", "-l", str(path), "-p"], capture_output=True, text=True, check=True).stdout
    return ast.literal_eval(out[out.index("{"):out.rindex("}") + 1])


for kind, stage in (("full", "stage"), ("portable", "stage-portable")):
    stage = ROOT / "build" / stage
    pkg = ROOT / "dist" / f"retrorsx-{ENV['VERSION']}-{kind}.pkg"
    check(pkg.is_file() and pkg.stat().st_size > 0, f"{kind}: no {pkg.name}")
    fields = sfo(stage / "PARAM.SFO")
    for key, want in (("TITLE", ENV["NAME"]), ("TITLE_ID", ENV["TITLE_ID"]), ("APP_VER", app_ver(ENV["VERSION"])),
                      ("CATEGORY", "HG")):  # HG: the XMB's Game column; CB would be Network
        check(fields.get(key) == want, f"{kind}: PARAM.SFO {key} is {fields.get(key)!r}, not {want!r}")
    for art in ("ICON0.PNG", "PIC1.PNG"):
        check((stage / art).read_bytes() == (ROOT / "assets" / art).read_bytes(), f"{kind}: {art} is not assets/{art}")
    check((stage / "USRDIR/EBOOT.BIN").stat().st_size > 0, f"{kind}: no launcher (USRDIR/EBOOT.BIN)")
    check((stage / "USRDIR/defaults/config").is_dir(), f"{kind}: no default core settings (USRDIR/defaults)")
    # the bezels are a download (patch 0027): bezels.zip in dist/updater, none in the package
    bezels = ROOT / "dist/updater/bezels.zip"
    with zipfile.ZipFile(bezels) as z:
        names = z.namelist()
    check(sum(n.endswith(".png") for n in names) >= 10 and "bezels/LICENSE" in names
          and not (stage / "USRDIR/overlays/bezels").exists(),
          f"{kind}: bezels and their LICENSE in dist/updater/bezels.zip, none in the package")
    snes = stage / "USRDIR/defaults/config/Snes9x/Snes9x.cfg"
    check(snes.is_file() and "overlays/bezels/NintendoSNES-nyny77.cfg" in snes.read_text(),
          f"{kind}: Snes9x's default settings name its bezel")
    theme = stage / "USRDIR/assets/xmb/monochrome"
    icons = len(list((theme / "png").glob("*.png")))
    if kind == "portable":
        # XMB's font and menu icons are a download (patch 0026): the system icons and the
        # notifications' icons stay, and the zip waits in dist/updater
        check(not (theme / "font.ttf").exists() and icons > 50 and (theme / "png/menu_pause.png").is_file()
              and (ROOT / "dist/updater/xmb-assets.zip").is_file() and (stage / "USRDIR/assets/COPYING").is_file(),
              f"portable: XMB's system and notification icons ({icons}), xmb-assets.zip or licence is missing")
    else:
        check((theme / "font.ttf").is_file() and icons > 100 and (stage / "USRDIR/assets/COPYING").is_file(),
              f"{kind}: the XMB menu's font, icons ({icons}) or licence is missing")
    fonts = {n: stage / "USRDIR/assets" / n for n in ("ozone/regular.ttf", "ozone/bold.ttf")}
    check(all(f.is_file() and f.stat().st_size < 600_000 for f in fonts.values())
          and all((stage / f"USRDIR/assets/pkg/{n}-fallback-font.ttf").is_file() for n in ("chinese", "korean")),
          f"{kind}: the menu's fonts are split (scripts/menu-fonts.py)")
    for menu, folder in (("ozone", "ozone/png/icons"), ("xmb", "xmb/monochrome/png")):
        game_icons = list((ROOT / "assets/game-icons" / menu).glob("*.png"))
        targets = [(i, stage / "USRDIR/assets" / folder / f"{i.stem}-content.png") for i in game_icons]
        packed = sum(t.is_file() and t.read_bytes() == i.read_bytes() for i, t in targets)
        check(packed == len(game_icons) >= 30, f"{kind}: {packed} of {len(game_icons)} colour game icons in {menu}")
    glyphs = list((ROOT / "assets/button-glyphs/xmb").glob("*.png"))
    packed = sum((stage / "USRDIR/assets/xmb/monochrome/png" / g.name).is_file()
                 and (stage / "USRDIR/assets/xmb/monochrome/png" / g.name).read_bytes() == g.read_bytes() for g in glyphs)
    check(packed == len(glyphs) >= 14, f"{kind}: {packed} of {len(glyphs)} PS3 button glyphs in the menu's icons")
    names = sorted((ROOT / "dist/updater").glob("names-*.txt"))
    check(len(names) >= 20 and not (stage / "USRDIR/thumbnails").exists(),
          f"{kind}: {len(names)} box art name lists in dist/updater, or thumbnails in the package")
    check((stage / "USRDIR/assets/wallpapers/retrorsx.png").read_bytes() == (ROOT / "assets/menu-wallpaper.png").read_bytes(),
          f"{kind}: no RetroRSX wallpaper (USRDIR/assets/wallpapers/retrorsx.png)")
    playlists = sorted((stage / "USRDIR/defaults/playlists").glob("*.lpl"))
    check(len(playlists) >= 30, f"{kind}: {len(playlists)} system playlists in USRDIR/defaults/playlists")
    external = set()
    for path in playlists:
        data = json.loads(path.read_text())
        check(data["scan_content_dir"].startswith("@ROMS@/") and data["items"] == [],
              f"{kind}: {path.name} is not an empty playlist of a ROMS folder")
        core = data["default_core_path"]
        # A list of a program outside RetroArch: an external emulator's (its launcher is in both packages)
        # or the GameCube player's (full package only, checked below)
        if "internal_content_dir" in data or Path(core).name.startswith("external_"):
            external.add(Path(core).name)
            continue
        if kind == "portable":
            check(core == "DETECT", f"portable: {path.name} names a core it lacks: {core}")
        else:
            check(core == "DETECT" or (stage / "USRDIR/cores" / Path(core).name).is_file(),
                  f"full: {path.name} names a missing core: {core}")
    infos = len(list((stage / "USRDIR/info").glob("*.info")))
    selfs = sorted(p.name for p in (stage / "USRDIR/cores").glob("*.SELF"))
    launchers = {n for n in selfs if n.startswith("external_")}
    selfs = [n for n in selfs if n not in launchers]
    check(launchers == external and all((stage / "USRDIR/info" / n.replace("_psl1ght.SELF", ".info")).is_file()
                                        for n in launchers),
          f"{kind}: launchers {sorted(launchers)} and external emulators' lists {sorted(external)} differ, or an info file is missing")
    print(f"{kind}: {len(launchers)} external emulators")
    player = "external_harissacube_libretro_psl1ght.SELF"
    gc = stage / "USRDIR/gamecube"
    check("harissacube_libretro_psl1ght.SELF" not in selfs, f"{kind}: private GameCube core included")
    if kind == "full":
        check(player in launchers, "full: missing standalone GameCube player")
        for item in ("LICENSE", "gc/font-licenses.txt", "gc/font_japanese.bin", "gc/font_western.bin"):
            check((gc / item).is_file(), f"full: missing gamecube/{item}")
        with zipfile.ZipFile(gc / "source.zip") as z:
            check({"upstream/core/hw/cx_system.cpp", "src/gamecube-player/main.cpp",
                   "src/gamecube-player/audio_queue.h", "scripts/gamecube-core.sh", "src/usb-drives/usb_drives.c",
                   "libntfs_ext/source/ntfs.c", "fatfs/source/ff.c", "fatfs/LICENSE.txt"} <= set(z.namelist())
                  and z.testzip() is None, "full: incomplete GameCube source")
        data = json.loads((stage / "USRDIR/defaults/playlists/Nintendo - GameCube.lpl").read_text())
        check(data["default_core_path"] == f"/dev_hdd0/game/{ENV['TITLE_ID']}/USRDIR/cores/{player}"
              and data["scan_file_exts"] == "iso|gcm|ciso" and data["scan_content_dir"] == "@ROMS@/gamecube"
              and data.get("keep_when_empty") is True and "internal_content_dir" not in data,
              "full: incorrect GameCube playlist")
    else:
        check(player not in launchers and not gc.exists(), "portable: unexpected GameCube player")
    if kind == "portable":
        check(selfs == ["retroarch_libretro_psl1ght.SELF"], f"portable: expected only the menu executable, found {selfs}")
        check(infos >= 40, f"portable: only {infos} core info files (the Core Downloader names cores by them)")
    else:
        check("retroarch_libretro_psl1ght.SELF" not in selfs, "full: the portable menu executable is in the full package")
        print(f"full: {len(selfs)} core executables")
        # The Core Downloader's files: one zip per core with only its SELF, listed with
        # the SELF's CRC32 (scripts/updater-files.py).
        updater = ROOT / "dist/updater"
        listed = {}
        for line in (updater / "index-extended").read_text().splitlines():
            date, crc, name = line.split(" ")
            check(re.fullmatch(r"\d{4}-\d\d-\d\d", date) and len(crc) == 8, f"updater: bad line {line!r}")
            listed[name] = int(crc, 16)
        check(set(listed) == {n + ".zip" for n in selfs}, "updater: index-extended does not list the full package's cores")
        check({p.name for p in updater.glob("*.SELF.zip")} == set(listed), "updater: zips differ from index-extended")
        for name, crc in listed.items():
            with zipfile.ZipFile(updater / name) as archive:
                check(archive.namelist() == [name[:-4]], f"updater: {name} holds {archive.namelist()}")
                data = archive.read(name[:-4])
                check(zlib.crc32(data) == crc and data == (stage / "USRDIR/cores" / name[:-4]).read_bytes(),
                      f"updater: {name} differs from the full package's SELF")
        print(f"updater: {len(listed)} cores-only zips and index-extended")

if failures:
    sys.exit("\n".join(failures))
print("full and portable packages: PARAM.SFO, XMB art, launcher, cores, playlists and Core Downloader files OK")
