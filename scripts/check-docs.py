"""Check the reading paths in a checkout and, optionally, the latest full build."""
import argparse
import csv
import re
import zipfile
from collections import Counter
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
README = (ROOT / "README.md").read_text()
DOCS = ROOT / "docs"
CORES = (DOCS / "cores.md").read_text()
VERSION = re.search(r"^VERSION=(.+)$", (ROOT / "versions.env").read_text(), re.M)[1]
MARK = "<!-- generated from staged core info -->"


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def check_links():
    count = 0
    for page in [ROOT / "README.md", *DOCS.rglob("*.md")]:
        for href in re.findall(r'\]\(([^)]+)\)', page.read_text()):
            if "://" in href:
                continue
            name, _, anchor = href.partition("#")
            target = page.parent / name if name else page
            check(target.exists(), f"{page}: missing {href}")
            if anchor:
                headers = re.findall(r"^#+ (.+)$", target.read_text(), re.M)
                slugs = [re.sub(r"[^\w -]", "", h.lower()).replace(" ", "-") for h in headers]
                check(anchor in slugs, f"{page}: missing heading {href}")
            count += 1
    index = (DOCS / "patches.md").read_text()
    for patch in (ROOT / "patches").rglob("*.patch"):
        check(f"(../{patch.relative_to(ROOT)})" in index, f"Missing patch link: {patch}")
    print(f"{count} local links and anchors OK")


def check_tables():
    results = Counter()
    # The active test matrix. Rows of set-aside systems are commented out; their PS3
    # measurements stay in ps3-samples.tsv as history.
    matrix = (ROOT / "scripts/ps3-test/matrix.tsv").read_text().splitlines()
    inputs = [line.split("\t") for line in matrix if line and not line.startswith("#")]
    # The owner's games, measured by hand, so not in the matrix.
    labels = {row[0] for row in inputs} | {"32x-chaotix", "n64-mario64"}
    with (DOCS / "internal/ps3-samples.tsv").open() as data:
        samples = {row["test"]: row for row in csv.DictReader(data, delimiter="\t")
                   if row["run"] in ("final", "extra", "psx-default", "recheck") and row["test"] in labels}
    measured = Counter()
    for row in samples.values():
        size, target = row["initial geometry and target"].split(" @ ")
        rounded = Decimal(target).quantize(Decimal("0.1"), ROUND_HALF_UP)
        measured[row["fps"].split()[0], size, float(rounded)] += 1
    for line in CORES.splitlines():
        if not line.startswith("|") or line.count("|") != 9:
            continue
        _, system, core, content, fps, size, notes, coverage, speed, _ = (
            item.strip() for item in line.split("|"))
        if coverage in ("Coverage", "---"):
            continue
        results[coverage, speed] += len(core.split(", "))
        if fps != "—":
            rate, target = fps.split(" / ")
            key = rate.split("–")[0], size.replace("×", "x"), float(target)
            check(measured[key] > 0, f"Check measurement for {core}: {key}")
            measured[key] -= 1
        if speed in ("Near target", "Below target"):
            check(fps != "—", f"Missing measurement for {core}")
            near = abs(float(rate.split("–")[0]) / float(target) - 1) <= 0.03
            check(near == (speed == "Near target"), f"Check rate for {core}")
    check(not any(measured.values()), f"Unmatched measurements: {+measured}")
    check(results == {("Content", "Near target"): 31, ("Content", "Below target"): 1,
                      ("Startup", "Near target"): 6, ("Missing files", "Unknown"): 1,
                      ("Untested", "Unknown"): 10}, f"Review core totals: {results}")
    for label in ("31 content tests", "1 slower game", "6 startup screens", "1 stopped", "10 untested"):
        check("| " + label in CORES, f"Review core summary: {label}")
    check(len(re.findall(r"^\| `", (DOCS / "bios.md").read_text().split(MARK)[-1], re.M)) == 47,
          "Expected 47 BIOS reference rows")
    for kind in ("full", "portable"):
        check(f"retrorsx-{VERSION}-{kind}.pkg" in README, f"Check {kind} version")
    candidates = {line.split()[2] for line in (ROOT / "cores.txt").read_text().splitlines()
                  if line.strip() and not line.startswith("#")}
    check(all(len(row) == 4 and row[3].isdigit() for row in inputs), "Bad matrix row")
    check(len(labels) == len(inputs) + 2 == 39 and labels == set(samples) | {"outrun-cannonball"},
          "Compare active matrix with hardware evidence")
    tested = {row[1] for row in inputs}
    check(tested <= candidates, f"Removed matrix cores: {tested - candidates}")
    print("49 combinations, core totals, package names and active matrix OK")
    return tested


def firmware_table(info, cores):
    rows = ["| Core ID | Menu name | Required | Optional | Unspecified |",
            "| --- | --- | --- | --- | --- |"]
    for core in sorted(cores):
        src = (info / (core + "_libretro.info")).read_text()
        fields = dict(re.findall(r'^([\w]+)\s*=\s*"([^"]*)"', src, re.M))
        groups = {"false": [], "true": [], "": []}
        for key, value in fields.items():
            if re.fullmatch(r"firmware\d+_path", key):
                flag = fields.get(key[:-4] + "opt", "").lower()
                groups[flag].append(f"`{value}`")
        name = fields["display_name"].replace("|", "&#124;")
        columns = [f"`{core}`", name] + ["<br>".join(g) or "—" for g in groups.values()]
        rows.append("| " + " | ".join(columns) + " |")
    return "\n".join(rows) + "\n"


def check_build(write):
    dist = ROOT / "dist"
    stage = ROOT / "build/stage/USRDIR"
    with (dist / "results.tsv").open() as data:
        rows = [r for r in csv.DictReader(data, delimiter="\t") if r["result"] == "ok"]
    cores = {r["core"] for r in rows}
    check(Counter(r["role"] for r in rows) == {"default": 42, "alternate": 7}
          and len(cores) == 47, "Expected the complete build. Check dist/results.tsv.")
    for kind in ("full", "portable"):
        check((dist / f"retrorsx-{VERSION}-{kind}.pkg").stat().st_size > 0, f"Empty {kind} PKG")
    for folder, suffix in ((stage / "cores", "_libretro_psl1ght.SELF"),
                           (dist / "cores", "_libretro_psl1ght.zip"),
                           (stage / "info", "_libretro.info")):
        check({p.name for p in folder.glob("*" + Path(suffix).suffix) if not p.name.startswith("external_")} ==
              {core + suffix for core in cores}, f"Unexpected file set in {folder}")
    for core in cores:
        with zipfile.ZipFile(dist / "cores" / (core + "_libretro_psl1ght.zip")) as archive:
            for path in (f"cores/{core}_libretro_psl1ght.SELF", f"info/{core}_libretro.info"):
                check(archive.read(path) == (stage / path).read_bytes(), f"ZIP mismatch: {path}")
    page = DOCS / "bios.md"
    intro, marker, old = page.read_text().partition(MARK)
    check(marker, "Missing BIOS table marker")
    expected = intro + MARK + "\n\n" + firmware_table(stage / "info", cores)
    if write:
        page.write_text(expected)
    check(page.read_text() == expected, "BIOS table changed. Review --write-bios output.")
    print("Full build inventory, ZIP contents and firmware reference OK")
    return cores


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", action="store_true", help="also check local full build outputs")
    parser.add_argument("--write-bios", action="store_true", help="regenerate firmware table from full build")
    args = parser.parse_args()
    built = check_build(args.write_bios) if args.build or args.write_bios else None
    check_links()
    matrix = check_tables()
    if built:
        check(matrix <= built, f"Missing matrix cores: {matrix - built}")
