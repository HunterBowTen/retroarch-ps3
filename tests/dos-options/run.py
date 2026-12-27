#!/usr/bin/env python3
"""Runs inside the container of scripts/dos-options-test.sh: writes to /dev_hdd0.

old-core.opt is the options file a PS3 with RetroRSX 0.2.56 had, new-core.opt the one the core with the
recompiler writes on a new installation."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

RA = "/ra"
COMMON = RA + "/libretro-common"
HERE = Path("/src/tests/dos-options")
if not os.path.exists("/.dockerenv"):
    sys.exit("run scripts/dos-options-test.sh")
sources = [f"{COMMON}/{f}.c" for f in """compat/fopen_utf8 compat/compat_strl compat/compat_strcasestr
    compat/compat_posix_string encodings/encoding_utf file/file_path file/file_path_io file/config_file
    file/config_file_io lists/dir_list lists/string_list file/retro_dirent string/stdstring
    streams/file_stream string/rstrtod vfs/vfs_implementation time/rtime""".split()]
subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                f"-I{RA}", f"-I{COMMON}/include", str(HERE / "test.c"), f"{RA}/retrorsx/dos_options.c",
                f"{RA}/retrorsx/default_remap.c",
                *sources, "-o", "/tmp/dos"], check=True)

CORE = "DOSBox-SVN"
DIR = Path("/dev_hdd0/home/00000001/retrorsx/config") / CORE
OPT = DIR / f"{CORE}.opt"
OLD = (HERE / "old-core.opt").read_bytes()
NEW = (HERE / "new-core.opt").read_bytes()
CPU, MODE = b'dosbox_svn_cpu_core = "', b'dosbox_svn_cpu_cycles_mode = "'
MOUSE = b'dosbox_svn_emulated_mouse = "'


def two(data):
    """The two options reset."""
    return data.replace(CPU + b"normal", CPU + b"dynamic").replace(MODE + b"fixed", MODE + b"max")


#: the old file with the two options reset, the right stick made the mouse and nothing else changed
RESET = two(OLD).replace(MOUSE + b"false", MOUSE + b"true")
failed = 0


def check(name, ok):
    global failed
    failed += not ok
    print(("ok    " if ok else "FAIL  ") + name)


def files():
    return {str(p.relative_to(DIR)): p.read_bytes() for p in DIR.rglob("*") if p.is_file()}


def reset(data=None, core=CORE, path=OPT):
    """A start of the core with this options file: what is in the folder afterwards, and whether the log has a line."""
    shutil.rmtree("/dev_hdd0", ignore_errors=True)
    DIR.mkdir(parents=True)
    if data is not None:
        path.write_bytes(data)
    return again(core, path)


def again(core=CORE, path=OPT):
    out = subprocess.run(["/tmp/dos", "reset", core, path], check=True, capture_output=True).stdout
    return files(), bool(out)


def get(key):
    return subprocess.run(["/tmp/dos", "get", OPT, key], check=True, capture_output=True, text=True).stdout.strip()


def pairs(data):
    """KEY=VALUE of each line, for the save RetroArch does."""
    return [line.replace(' = "', "=", 1)[:-1] for line in data.decode().splitlines()]


def unchanged(name, data):
    check(name, reset(data) == ({OPT.name: data}, False))


check("the test's own files differ in the two options and the mouse",
      RESET != OLD and len(RESET) == len(OLD) - 2 and OLD.count(b"normal") == 1 and OLD.count(b'"fixed"') == 1
      and OLD.count(MOUSE + b"false") == 1)

got, logged = reset(OLD)
check("the old defaults are reset, the rest of the file is the same byte for byte", got == {OPT.name: RESET})
check("the log says so", logged)
check("RetroArch reads the new values", (get("dosbox_svn_cpu_core"), get("dosbox_svn_cpu_cycles_mode")) == ("dynamic", "max"))
check("the right stick is the mouse", get("dosbox_svn_emulated_mouse") == "true")
check("the cycles the user had stay for the fixed mode",
      (get("dosbox_svn_cpu_cycles"), get("dosbox_svn_cpu_cycles_multiplier")) == ("5", "1000"))
check("a second start changes nothing", again() == ({OPT.name: RESET}, False))

# The user puts the old values back in the menu: RetroArch saves every option of the running core
old_again = ["dosbox_svn_cpu_core=normal", "dosbox_svn_cpu_cycles_mode=fixed", "dosbox_svn_cpu_cycles=5",
             "dosbox_svn_cpu_cycles_multiplier=1000"]
subprocess.run(["/tmp/dos", "save", OPT, *pairs(NEW), *old_again], check=True)
chosen = OPT.read_bytes()
check("the user sets the old values again: RetroArch saves them", get("dosbox_svn_cpu_core") == "normal" and chosen != RESET)
check("values set again on purpose are kept", again() == ({OPT.name: chosen}, False))
check("and at the start after that", again() == ({OPT.name: chosen}, False))

unchanged("a new installation's file", NEW)
for name, key, old, new in (
        ("the dynamic core chosen", "cpu_core", "normal", "dynamic"),
        ("the automatic mode chosen", "cpu_cycles_mode", "fixed", "auto"),
        ("3,000 cycles chosen", "cpu_cycles", "5", "3"),
        ("50,000 cycles chosen", "cpu_cycles_multiplier", "1000", "10000"),
        ("5,300 cycles chosen", "cpu_cycles_fine", "0", "3")):
    line = f'dosbox_svn_{key} = "'.encode()
    assert line + old.encode() + b'"' in OLD
    unchanged(f"a value of the user's is kept: {name}", OLD.replace(line + old.encode() + b'"', line + new.encode() + b'"'))
unchanged("another computer's defaults, 10,000 cycles",
          OLD.replace(b'cpu_cycles = "5"', b'cpu_cycles = "1"').replace(b'multiplier = "1000"', b'multiplier = "10000"'))

other = OLD.replace(b'dosbox_svn_memory_size = "16"', b'dosbox_svn_memory_size = "32"').replace(b'"sb16"', b'"gus"')
got, _ = reset(other)
check("other options the user changed stay, the two and the mouse are reset",
      got == {OPT.name: two(other).replace(MOUSE + b"false", MOUSE + b"true")})
mouse_on = OLD.replace(MOUSE + b"false", MOUSE + b"true")
check("the mouse already on: the two are reset, the mouse line is as it was", reset(mouse_on) == ({OPT.name: two(mouse_on)}, True))
no_mouse = OLD.replace(MOUSE + b'false"\n', b"")
check("no mouse line: the two are reset, none is added", reset(no_mouse) == ({OPT.name: two(no_mouse)}, True))
mouse_odd = OLD.replace(MOUSE + b"false", MOUSE + b"maybe")
check("an unknown mouse value stays", reset(mouse_odd) == ({OPT.name: two(mouse_odd)}, True))
mouse_only = NEW.replace(MOUSE + b"true", MOUSE + b"false")
unchanged("the new core's file with the mouse turned off", mouse_only)
unchanged("the mouse line twice", OLD + MOUSE + b'false"\n')

odd = b"# mine\r\n\r\n  unknown_key = \"x = y\"\r\n" + OLD.replace(b"\n", b"\r\n")[:-2] + b"\r\n# no line break at the end"
got, _ = reset(odd)
check("comments, unknown keys, CRLF and a missing last line break are kept",
      got == {OPT.name: two(odd).replace(MOUSE + b"false", MOUSE + b"true")})
bare = OLD.replace(b'"', b"")
got, _ = reset(bare)
check("values without quotes", got == {OPT.name: bare.replace(b"cpu_core = normal", b"cpu_core = dynamic")
                                       .replace(b"cycles_mode = fixed", b"cycles_mode = max")
                                       .replace(b"emulated_mouse = false", b"emulated_mouse = true")})

check("no options file: none is made", reset() == ({}, False))
check("another core's file with the same lines", reset(OLD, "DOSBox-Pure") == ({OPT.name: OLD}, False))
reset(OLD)
game = DIR / "A game.opt"
game.write_bytes(OLD)
OPT.write_bytes(OLD)
check("a game's own options file beside it is not touched", again() == ({OPT.name: RESET, game.name: OLD}, True))
check("the options path is a folder", reset(path=DIR / "sub" / "..") == ({}, False))

cpu_line = CPU + b'normal"\n'
for name, data in (
        ("an empty file", b""),
        ("zero bytes", b"\0" * 4096),
        ("a zero byte in the text", OLD.replace(b"dosbox_svn_gus ", b"dosbox_svn_gus\0")),
        ("random bytes", bytes((i * 197 + 31) % 256 for i in range(5000))),
        ("cut in a value", OLD[:OLD.index(MODE) + len(MODE) + 2]),
        ("cut before the cycles", OLD[:OLD.index(b"dosbox_svn_cpu_cycles_mode")]),
        ("a quote that never closes", OLD.replace(CPU + b'normal"', CPU + b"normal")),
        ("no equals sign", OLD.replace(b'dosbox_svn_cpu_cycles = "5"', b'dosbox_svn_cpu_cycles "5"')),
        ("an option twice", OLD + cpu_line),
        ("an option twice, with two values", OLD + CPU + b'dynamic"\n'),
        ("one long line", b"dosbox_svn_cpu_core = \"" + b"n" * 60000 + b'"\n'),
        ("larger than an options file", OLD + b"# " + b"x" * 70000 + b"\n"),
        ("only line breaks", b"\n\r\n" * 2000),
        ("only the two options", cpu_line + MODE + b'fixed"\n')):
    unchanged(f"a broken file is left alone: {name}", data)

shutil.rmtree("/dev_hdd0", ignore_errors=True)
check("no folder at all", subprocess.run(["/tmp/dos", "reset", CORE, OPT]).returncode == 0 and not DIR.exists())

# The core's default controls: the remap file RetroRSX ships, copied once
USRDIR = Path("/dev_hdd0/game/RRSX00001/USRDIR")
SHIPPED = USRDIR / "defaults/remaps" / CORE / f"{CORE}.rmp"
REMAPS = Path("/dev_hdd0/home/00000001/retrorsx/remaps")
RMP = REMAPS / CORE / f"{CORE}.rmp"
MARK = REMAPS / CORE / f"{CORE}.rmp.default"
DEFAULT = (Path("/src/defaults/remaps") / CORE / f"{CORE}.rmp").read_bytes()


def remap(core=CORE, fresh=True, shipped=DEFAULT):
    """A start of a core: the user's remap files afterwards, and whether the log has a line."""
    if fresh:
        shutil.rmtree("/dev_hdd0", ignore_errors=True)
    if shipped is not None:
        SHIPPED.parent.mkdir(parents=True, exist_ok=True)
        SHIPPED.write_bytes(shipped)
    run = subprocess.run(["/tmp/dos", "remap", USRDIR, REMAPS, core], check=True, capture_output=True)
    found = {str(p.relative_to(REMAPS)): p.read_bytes() for p in REMAPS.rglob("*") if p.is_file()} if REMAPS.exists() else {}
    return found, bool(run.stdout), bool(run.stderr)


def rmps(found):
    return {name: data for name, data in found.items() if not name.endswith(".default")}


got, logged, _ = remap()
check("a user with no remap for the core gets the default, as shipped", rmps(got) == {f"{CORE}/{RMP.name}": DEFAULT} and logged)
check("and a note that it was offered", MARK.exists())
check("the shipped file is read as RetroArch reads it",
      subprocess.run(["/tmp/dos", "get", RMP, "input_libretro_device_p1"], capture_output=True, text=True).stdout.strip() == "3"
      and subprocess.run(["/tmp/dos", "get", RMP, "input_player1_key_b"], capture_output=True, text=True).stdout.strip() == "13")
check("only port 1 has keys", b"input_player2_key" not in DEFAULT and b'input_libretro_device_p2 = "3"' in DEFAULT)
before = remap(fresh=False)
check("a second start copies nothing and logs nothing", rmps(before[0]) == rmps(got) and not before[1])
RMP.write_bytes(b'input_libretro_device_p1 = "1"\n')
got, logged, _ = remap(fresh=False)
check("a remap the user changed stays (the pad as a joystick again)", got[f"{CORE}/{RMP.name}"] == b'input_libretro_device_p1 = "1"\n' and not logged)
got, logged, _ = remap(fresh=False, shipped=DEFAULT + b"# a later release\n")
check("also when an update ships another default", got[f"{CORE}/{RMP.name}"] == b'input_libretro_device_p1 = "1"\n' and not logged)
RMP.unlink()
got, logged, _ = remap(fresh=False)
check("a remap the user removed is not given again", rmps(got) == {} and not logged)

shutil.rmtree("/dev_hdd0", ignore_errors=True)
RMP.parent.mkdir(parents=True)
RMP.write_bytes(b"mine\n")
(RMP.parent / "A game.rmp").write_bytes(b"game\n")
got, logged, _ = remap(fresh=False)
check("a remap from before the update is left alone, and a game's beside it",
      rmps(got) == {f"{CORE}/{RMP.name}": b"mine\n", f"{CORE}/A game.rmp": b"game\n"} and not logged)
check("it is noted as offered all the same", MARK.exists())
RMP.unlink()
check("so removing it later does not bring the default", rmps(remap(fresh=False)[0]) == {f"{CORE}/A game.rmp": b"game\n"})

shutil.rmtree("/dev_hdd0", ignore_errors=True)
(REMAPS / CORE).mkdir(parents=True)
(REMAPS / CORE / "A game.rmp").write_bytes(b"game\n")
got, logged, _ = remap(fresh=False)
check("only a game's remap there: the core's default is added beside it",
      rmps(got) == {f"{CORE}/{RMP.name}": DEFAULT, f"{CORE}/A game.rmp": b"game\n"} and logged)

check("a core with no shipped default gets nothing", remap("Nestopia") == ({}, False, False))
check("no defaults folder in the package", remap(shipped=None)[0] == {})
shutil.rmtree("/dev_hdd0", ignore_errors=True)
SHIPPED.parent.mkdir(parents=True)
SHIPPED.write_bytes(DEFAULT)
check("a core name with a slash is refused",
      subprocess.run(["/tmp/dos", "remap", USRDIR, REMAPS, "../x"]).returncode == 0 and not REMAPS.joinpath("..", "x").exists())
shutil.rmtree(REMAPS, ignore_errors=True)
REMAPS.parent.mkdir(parents=True, exist_ok=True)
REMAPS.write_bytes(b"")
got = subprocess.run(["/tmp/dos", "remap", USRDIR, REMAPS, CORE], capture_output=True)
check("the remap folder cannot be made: a warning, no crash", got.returncode == 0 and bool(got.stderr) and REMAPS.read_bytes() == b"")
REMAPS.unlink()
got, logged, _ = remap(fresh=False)
check("and the start after that copies it", rmps(got) == {f"{CORE}/{RMP.name}": DEFAULT} and logged)
print(f"{failed} failed")
sys.exit(1 if failed else 0)
