#!/usr/bin/env python3
"""Checks the staged full and portable packages after `scripts/build.sh --all --portable`.

What a PS3 reads from each package: PARAM.SFO's title, ID and version, the XMB art and the
launcher. Run from anywhere; needs the toolchain's `sfo` on PATH.
"""
import ast
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENV = dict(re.findall(r"^(\w+)=(.*)$", (ROOT / "versions.env").read_text(), re.M))
failures = []


def check(condition, message):
    if not condition:
        failures.append(message)


def app_ver(version):
    major, minor, patch = (int(x) for x in version.split("."))
    return f"{major:02d}.{minor}{patch}"


def sfo(path):
    out = subprocess.run(["sfo", "-l", str(path), "-p"], capture_output=True, text=True, check=True).stdout
    return ast.literal_eval(out[out.index("{"):out.rindex("}") + 1])


for kind, stage in (("full", "stage"), ("portable", "stage-portable")):
    stage = ROOT / "build" / stage
    pkg = ROOT / "dist" / f"retrorsx-{ENV['VERSION']}-{kind}.pkg"
    check(pkg.is_file() and pkg.stat().st_size > 0, f"{kind}: no {pkg.name}")
    fields = sfo(stage / "PARAM.SFO")
    for key, want in (("TITLE", ENV["NAME"]), ("TITLE_ID", ENV["TITLE_ID"]), ("APP_VER", app_ver(ENV["VERSION"]))):
        check(fields.get(key) == want, f"{kind}: PARAM.SFO {key} is {fields.get(key)!r}, not {want!r}")
    for art in ("ICON0.PNG", "PIC1.PNG"):
        check((stage / art).read_bytes() == (ROOT / "assets" / art).read_bytes(), f"{kind}: {art} is not assets/{art}")
    check((stage / "USRDIR/EBOOT.BIN").stat().st_size > 0, f"{kind}: no launcher (USRDIR/EBOOT.BIN)")
    check((stage / "USRDIR/defaults/config").is_dir(), f"{kind}: no default core settings (USRDIR/defaults)")
    selfs = sorted(p.name for p in (stage / "USRDIR/cores").glob("*.SELF"))
    if kind == "portable":
        check(selfs == ["retroarch_libretro_psl1ght.SELF"], f"portable: expected only the menu executable, found {selfs}")
    else:
        check("retroarch_libretro_psl1ght.SELF" not in selfs, "full: the portable menu executable is in the full package")
        print(f"full: {len(selfs)} core executables")

if failures:
    sys.exit("\n".join(failures))
print("full and portable packages: PARAM.SFO, XMB art, launcher and cores OK")
