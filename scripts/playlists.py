#!/usr/bin/env python3
"""Writes the empty system playlists a package ships, one per system of docs/usb-drives.md.

    scripts/playlists.py CORE_INFO_DIR CORES_TXT TITLE_ID DEST [CORE...]

Each playlist is named after its libretro database, so XMB shows the system's icon, and
records a scan of its ROMS folder: Refresh Playlist fills it. "@ROMS@" stands for the
ROMS folder; RetroArch (patch 0013) copies a playlist to the user's playlists only when
that folder exists on a drive, and puts the drive's path in. The CORE arguments are the
cores in the package: a system's playlist starts its games in its first core among them
(cores.txt order), or asks for a core when none is in the package (the portable one).

The external emulators' systems (EXTERNAL) start in their launcher. A system whose launcher
is not in the package beside DEST (USRDIR/cores) gets no list. When the CORE arguments name the
same emulator as a core of ours (BUILTIN), its games start in that core instead, like any system's.
"""
import json
import re
import sys
from pathlib import Path

# (playlist and database name, folder under ROMS, cores.txt system, extensions,
#  search subfolders, look inside zip and 7z archives). Subfolders are searched for
#  every system but the arcade sets and Doom, whose folders may hold BIOS, sample or
#  add-on files that are not games: on a PS3, games in subfolders were missed.
# The menu's default order of the systems is in RetroArch's retrorsx/system_order.c: add a new playlist's name there too.
PLAYLISTS = [
    ("Nintendo - Nintendo Entertainment System", "nes", "nes", "nes|unf|unif", True, True),
    ("Nintendo - Family Computer Disk System", "nes", "nes", "fds", True, True),
    ("Nintendo - Super Nintendo Entertainment System", "snes", "snes", "sfc|smc|swc|fig|bs|st", True, True),
    ("Nintendo - Game Boy", "gb", "gb", "gb|dmg", True, True),
    ("Nintendo - Game Boy Color", "gb", "gb", "gbc|cgb", True, True),
    ("Nintendo - Game Boy Advance", "gba", "gba", "gba", True, True),
    ("Nintendo - Virtual Boy", "virtualboy", "virtualboy", "vb|vboy", True, True),
    ("Nintendo - Pokemon Mini", "pokemini", "pokemini", "min", True, True),
    ("Handheld Electronic Game", "gameandwatch", "gameandwatch", "mgw", True, True),
    ("Sega - Mega Drive - Genesis", "megadrive", "megadrive", "md|smd|gen|bin", True, True),
    ("Sega - Master System - Mark III", "mastersystem", "mastersystem", "sms", True, True),
    ("Sega - Game Gear", "gamegear", "mastersystem", "gg", True, True),
    ("Sega - Mega-CD - Sega CD", "segacd", "megadrive", "cue|chd|m3u", True, False),
    ("Sega - SG-1000", "sg1000", "mastersystem", "sg", True, True),
    ("Sega - 32X", "sega32x", "32x", "32x", True, True),
    ("Sega - Dreamcast", "dreamcast", "dreamcast", "gdi|cue|cdi|chd|mds|nrg", True, False),
    ("Nintendo - Nintendo 64", "n64", "n64", "z64|n64|v64", True, False),
    ("Sony - PlayStation", "psx", "psx", "cue|chd|pbp|m3u", True, False),
    ("NEC - PC Engine - TurboGrafx 16", "pcengine", "pce", "pce", True, True),
    ("NEC - PC Engine CD - TurboGrafx-CD", "pcengine", "pce", "cue|chd", True, False),
    ("NEC - PC Engine SuperGrafx", "supergrafx", "supergrafx", "sgx|pce", True, True),
    ("SNK - Neo Geo Pocket", "ngp", "ngp", "ngp", True, True),
    ("SNK - Neo Geo Pocket Color", "ngp", "ngp", "ngc|ngpc|npc", True, True),
    ("SNK - Neo Geo CD", "neogeocd", "neocd", "cue|chd", True, False),
    ("Bandai - WonderSwan", "wonderswan", "wonderswan", "ws", True, True),
    ("Bandai - WonderSwan Color", "wonderswan", "wonderswan", "wsc", True, True),
    ("Atari - 2600", "atari2600", "atari2600", "a26|bin", True, True),
    ("Atari - 7800", "atari7800", "atari7800", "a78|bin", True, True),
    ("Atari - Lynx", "atarilynx", "lynx", "lnx", True, True),
    ("Mattel - Intellivision", "intellivision", "intellivision", "int|bin|rom", True, True),
    ("GCE - Vectrex", "vectrex", "vectrex", "vec|bin", True, True),
    ("MAME 2003-Plus", "arcade", "arcade-mame", "zip", False, False),
    ("SNK - Neo Geo", "neogeo", "neogeo", "zip|7z", False, False),
    ("Capcom - CPS-1 and CPS-2", "cps", "cps", "zip|7z", False, False),
    ("Coleco - ColecoVision", "colecovision", "msx", "col", True, True),
    ("Commodore - Amiga", "amiga", "amiga", "adf|adz|dms|ipf|hdf|hdz|lha|m3u", True, False),
    ("Commodore - 64", "c64", "c64", "d64|d71|d81|g64|t64|tap|prg|crt|m3u", True, False),
    ("Sinclair - ZX Spectrum", "zxspectrum", "zxspectrum", "tzx|tap|z80|sna|szx|dsk|trd|scl", True, False),
    ("Amstrad - CPC", "amstradcpc", "cpc", "dsk|sna|cdt|tap|cpr|m3u", True, False),
    ("Microsoft - MSX", "msx", "msx", "rom|mx1|mx2|dsk|cas", True, True),
    ("Atari - 8-bit Family", "atari800", "atari8bit", "atr|xex|car|cas|xfd|atx|com", True, False),
    ("DOOM", "ports/doom", "doom", "wad", False, False),
]

# Systems played by an external emulator, a PS3 application of its own (src/external-emulators):
# (playlist and database name, folder under ROMS on a FAT32 USB drive, emulator id, extensions,
#  the folder where the emulator finds games on the internal drive).
# None in this release: the Nintendo 64 is a core (src/n64-core).
EXTERNAL = []
# Left for a later release: no list in the package, and its launcher's info file is in
# src/external-emulators/later. The private GameCube core's test (scripts/ps3-test/gamecube.py) uses the row.
LATER = [
    ("Nintendo - GameCube", "gamecube", "playcube", "iso|gcm|rvz|ciso|gcz", "/dev_hdd0/GCISO"),
]
EXTERNAL_INFO = Path(__file__).resolve().parent.parent / "src/external-emulators/info"
# Emulators that also exist as a core of ours, and the core's info file. Not in cores.txt yet: experiments.
SOURCES = Path(__file__).resolve().parent.parent / "src"
BUILTIN = {
    "playcube": ("harissacube", SOURCES / "gamecube-core/harissacube_libretro.info"),
}


def core_info(info, core):
    """A core's info file: our own for a core whose libretro side is in src/, else libretro's."""
    own = sorted(SOURCES.glob(f"*/{core}_libretro.info"))
    return own[0] if own else info / f"{core}_libretro.info"


def info_field(path, key):
    match = re.search(rf'^{key}\s*=\s*"([^"]*)"', path.read_text(), re.M)
    return match.group(1) if match else ""


def playlist_of(folder, core_path, core_name, exts, recursive, archives):
    return {
        "version": "1.5",
        "default_core_path": core_path,
        "default_core_name": core_name,
        "label_display_mode": 0,
        "right_thumbnail_mode": 0,
        "left_thumbnail_mode": 0,
        "thumbnail_match_mode": 0,
        "sort_mode": 0,
        "scan_content_dir": f"@ROMS@/{folder}",
        "scan_file_exts": exts,
        "scan_dat_file_path": "",
        "scan_database_name": "",
        "scan_search_recursively": recursive,
        "scan_search_archives": archives,
        "scan_filter_dat_content": False,
        "scan_omit_db_ref": False,
        "scan_overwrite_playlist": False,
        # 4: no database (the PS3 build reads none). 0 would match against
        # databases and label every entry with the folder's name, which
        # breaks thumbnail downloads.
        "scan_db_usage": 4,
        "items": [],
    }


def write(dest, name, playlist):
    (dest / f"{name}.lpl").write_text(json.dumps(playlist, indent=2) + "\n")


def builtin_playlist(emulator, title_id):
    core, info = BUILTIN[emulator]
    name, folder = next(row[:2] for row in EXTERNAL + LATER if row[2] == emulator)
    path = f"/dev_hdd0/game/{title_id}/USRDIR/cores/{core}_libretro_psl1ght.SELF"
    # Only external launchers have internal_content_dir. It excludes NTFS and exFAT.
    return name, playlist_of(folder, path, info_field(info, "display_name"),
                             info_field(info, "supported_extensions"), True, False)


def gamecube_player(title_id):
    """Only full packages include the separate PS3 player, staged by gamecube-player.sh."""
    core = "external_harissacube_libretro"
    info = SOURCES / "gamecube-player" / (core + ".info")
    path = f"/dev_hdd0/game/{title_id}/USRDIR/cores/{core}_psl1ght.SELF"
    playlist = playlist_of("gamecube", path, info_field(info, "display_name"),
                           info_field(info, "supported_extensions"), True, False)
    # The player reads every drive RetroRSX does (it links src/usb-drives), so this is a list like a core's,
    # with no internal_content_dir. RetroRSX keeps it in the menu when no drive has GameCube games.
    playlist["keep_when_empty"] = True
    return "Nintendo - GameCube", playlist


def main():
    info, cores_txt, title_id, dest = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
    shipped = set(sys.argv[5:])
    ranked = {}
    for line in cores_txt.read_text().splitlines():
        fields = line.split()
        if fields and not line.startswith("#"):
            ranked.setdefault(fields[0], []).append((int(fields[1]), fields[2]))
    dest.mkdir(parents=True, exist_ok=True)
    for name, folder, system, exts, recursive, archives in PLAYLISTS:
        if system not in ranked:
            sys.exit(f"playlists.py: no system {system} in cores.txt")
        core = next((c for _, c in sorted(ranked[system]) if c in shipped), None)
        if core:
            core_path = f"/dev_hdd0/game/{title_id}/USRDIR/cores/{core}_libretro_psl1ght.SELF"
            core_name = info_field(core_info(info, core), "display_name")
        else:
            core_path = core_name = "DETECT"
        write(dest, name, playlist_of(folder, core_path, core_name, exts, recursive, archives))
    external = 0
    for name, folder, emulator, exts, internal in EXTERNAL:
        if emulator in BUILTIN and BUILTIN[emulator][0] in shipped:
            write(dest, *builtin_playlist(emulator, title_id))
            print(f"{name}: in the core {BUILTIN[emulator][0]}")
            continue
        if not (dest.resolve().parents[1] / f"cores/external_{emulator}_libretro_psl1ght.SELF").is_file():
            continue
        external += 1
        core_path = f"/dev_hdd0/game/{title_id}/USRDIR/cores/external_{emulator}_libretro_psl1ght.SELF"
        core_name = info_field(EXTERNAL_INFO / f"external_{emulator}_libretro.info", "display_name")
        playlist = playlist_of(folder, core_path, core_name, exts, True, False)
        # Read by RetroRSX's retrorsx/playlists.c when it makes the user's list
        playlist["internal_content_dir"] = internal
        write(dest, name, playlist)
    print(f"{len(PLAYLISTS)} system playlists and {external} for external emulators, default cores: {'yes' if shipped else 'none (portable)'}")


if __name__ == "__main__":
    main()
