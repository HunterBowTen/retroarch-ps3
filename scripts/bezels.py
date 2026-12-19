#!/usr/bin/env python3
"""Puts the bezels of bezels.txt into a package and points each core at its own.

    scripts/bezels.py <overlay-borders checkout> <bezels.txt> <TITLE_ID> <stage>/USRDIR

Copies each bezel (a PNG and its overlay .cfg) and the set's LICENSE to USRDIR/overlays/bezels,
and appends input_overlay to the core's default override in USRDIR/defaults/config. The bezel
shows only once the user turns Display Overlay on: input_overlay_enable stays off.
"""
import shutil
import sys
from pathlib import Path

SET = "16x9 Collections/NyNy77 1080 Bezel"


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    src, table, title_id, usrdir = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
    out = usrdir / "overlays" / "bezels"
    out.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src / "LICENSE", out / "LICENSE")
    cores = 0
    for line in table.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        core, bezel = line.split("\t")
        for ext in ("png", "cfg"):
            name = f"{bezel}-nyny77.{ext}"
            if not (src / SET / name).is_file():
                sys.exit(f"bezels.txt: no {name} in {SET}")
            shutil.copyfile(src / SET / name, out / name)
        cfg = usrdir / "defaults" / "config" / core / f"{core}.cfg"
        if not cfg.is_file():
            sys.exit(f"bezels.txt: no defaults/config/{core}/{core}.cfg")
        with cfg.open("a", encoding="utf-8") as f:
            f.write(
                "\n# RetroRSX default: this system's bezel, shown once Display Overlay is on\n"
                "# (Settings, On-Screen Display, On-Screen Overlay). Opacity 1: a solid frame.\n"
                f'input_overlay = "/dev_hdd0/game/{title_id}/USRDIR/overlays/bezels/{bezel}-nyny77.cfg"\n'
                'input_overlay_opacity = "1.000000"\n'
            )
        cores += 1
    images = len(list(out.glob("*.png")))
    size = sum(p.stat().st_size for p in out.iterdir()) / 1e6
    print(f"bezels: {images} images ({size:.1f} MB) for {cores} cores", file=sys.stderr)


if __name__ == "__main__":
    main()
