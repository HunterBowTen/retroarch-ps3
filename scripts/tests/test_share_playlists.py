#!/usr/bin/env python3
"""Tests for scripts/share_playlists.py against a temporary fixture share."""
import ast
import json
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "share_playlists.py"
SERVER = "192.168.1.20"


def write_template(folder, stem, exts, recursive, archives, core):
    data = {
        "version": "1.5",
        "default_core_path": f"/dev_hdd0/game/RRSX00001/USRDIR/cores/{core}.SELF",
        "default_core_name": "Test Core",
        "label_display_mode": 0,
        "right_thumbnail_mode": 0,
        "left_thumbnail_mode": 0,
        "thumbnail_match_mode": 0,
        "sort_mode": 0,
        "scan_content_dir": f"@ROMS@/{stem}",
        "scan_file_exts": exts,
        "scan_dat_file_path": "",
        "scan_database_name": "",
        "scan_search_recursively": recursive,
        "scan_search_archives": archives,
        "scan_filter_dat_content": False,
        "scan_omit_db_ref": False,
        "scan_overwrite_playlist": False,
        "scan_db_usage": 4,
        "items": [],
    }
    (folder / f"{stem}.lpl").write_text(json.dumps(data, indent=2) + "\n")
    return data


def write_zip(path, members):
    with zipfile.ZipFile(path, "w") as archive:
        for name in members:
            archive.writestr(name, b"data")


def base_fixture(root):
    templates = root / "templates"
    share = root / "share"
    templates.mkdir()
    share.mkdir()
    gb = write_template(templates, "Nintendo - Game Boy", "gb|dmg", True, True, "gambatte")
    psx = write_template(templates, "Sony - PlayStation", "cue|chd|pbp|m3u", True, False, "pcsx")
    snes = write_template(templates, "Nintendo - Super Nintendo Entertainment System",
                          "sfc|smc", True, True, "snes9x")
    nes = write_template(templates, "Nintendo - Nintendo Entertainment System",
                         "nes", True, True, "fceumm")
    arcade = write_template(templates, "Arcade", "zip", False, False, "mame2003")

    gb_dir = share / "Roms" / "Nintendo - Game Boy"
    (gb_dir / "Subfolder").mkdir(parents=True)
    write_zip(gb_dir / "Tetris (World) (Rev 1).zip",
              ["Tetris (World) (Rev 1).gb", "Tetris (World) (Rev 1) (Alt).gb", "readme.txt"])
    write_zip(gb_dir / "Bonus Art.zip", ["art.png"])
    (gb_dir / "Metroid II (USA).gb").write_bytes(b"rom")
    (gb_dir / "Subfolder" / "Zelda (USA).GB").write_bytes(b"rom")

    psx_dir = share / "Roms" / "Sony - PlayStation"
    psx_dir.mkdir(parents=True)
    (psx_dir / "Game One (USA).cue").write_text("FILE \"Game One (USA).bin\" BINARY\n")
    (psx_dir / "Game One (USA).bin").write_bytes(b"data")
    (psx_dir / "Game Two (USA) (Disc 1).cue").write_text("FILE \"Disc 1.bin\" BINARY\n")
    (psx_dir / "Game Two (USA) (Disc 1).bin").write_bytes(b"data")
    (psx_dir / "Game Two (USA) (Disc 2).cue").write_text("FILE \"Disc 2.bin\" BINARY\n")
    (psx_dir / "Game Two (USA) (Disc 2).bin").write_bytes(b"data")
    (psx_dir / "Game Two.m3u").write_text(
        "Game Two (USA) (Disc 1).cue\n\nGame Two (USA) (Disc 2).cue\nMissing.cue\n")
    (psx_dir / "Single Game.chd").write_bytes(b"data")

    (share / "Roms" / "Nintendo - Super Nintendo Entertainment System").mkdir(parents=True)

    arcade_dir = share / "Roms" / "Arcade"
    (arcade_dir / "Sub").mkdir(parents=True)
    write_zip(arcade_dir / "Top Game.zip", ["x.txt"])
    write_zip(arcade_dir / "Sub" / "Deep Game.zip", ["y.txt"])
    return templates, share, {"gb": gb, "psx": psx, "snes": snes, "nes": nes, "arcade": arcade}


def item(path, label, stem):
    return {
        "path": path,
        "label": label,
        "core_path": "DETECT",
        "core_name": "DETECT",
        "crc32": "00000000|crc",
        "db_name": f"{stem}.lpl",
    }


def run(script_args):
    result = subprocess.run([sys.executable, str(SCRIPT), *script_args],
                            capture_output=True, text=True)
    if result.returncode != 0:
        raise AssertionError(f"script failed ({result.returncode}):\n{result.stdout}\n{result.stderr}")
    return result


class SharePlaylistsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.templates, self.share, self.headers = base_fixture(self.root)
        self.out = self.root / "out"

    def tearDown(self):
        self.tmp.cleanup()

    def args(self, *extra):
        return ["--templates", str(self.templates), "--share", str(self.share),
                "--server", SERVER, "--out", str(self.out), *extra]

    def test_fills_lists_exactly(self):
        output = run(self.args()).stdout
        written = sorted(p.name for p in self.out.glob("*.lpl"))
        self.assertEqual(written, ["Arcade.lpl", "Nintendo - Game Boy.lpl", "Sony - PlayStation.lpl"])
        self.assertIn("skip Nintendo - Super Nintendo Entertainment System:", output)
        self.assertIn("skip Nintendo - Nintendo Entertainment System:", output)

        gb_url = f"ps3net://{SERVER}/Roms/Nintendo - Game Boy"
        gb_expected = dict(self.headers["gb"])
        gb_expected["scan_content_dir"] = gb_url
        gb_expected["items"] = [
            item(f"{gb_url}/Metroid II (USA).gb", "Metroid II (USA)", "Nintendo - Game Boy"),
            item(f"{gb_url}/Tetris (World) (Rev 1).zip#Tetris (World) (Rev 1).gb",
                 "Tetris (World) (Rev 1)", "Nintendo - Game Boy"),
            item(f"{gb_url}/Tetris (World) (Rev 1).zip#Tetris (World) (Rev 1) (Alt).gb",
                 "Tetris (World) (Rev 1) (Alt)", "Nintendo - Game Boy"),
            item(f"{gb_url}/Subfolder/Zelda (USA).GB", "Zelda (USA)", "Nintendo - Game Boy"),
        ]
        gb_text = (self.out / "Nintendo - Game Boy.lpl").read_text()
        self.assertEqual(gb_text, json.dumps(gb_expected, indent=2) + "\n")
        self.assertEqual(list(json.loads(gb_text).keys()), list(gb_expected.keys()))

        psx_url = f"ps3net://{SERVER}/Roms/Sony - PlayStation"
        psx_expected = dict(self.headers["psx"])
        psx_expected["scan_content_dir"] = psx_url
        psx_expected["items"] = [
            item(f"{psx_url}/Game One (USA).cue", "Game One (USA)", "Sony - PlayStation"),
            item(f"{psx_url}/Game Two.m3u", "Game Two", "Sony - PlayStation"),
            item(f"{psx_url}/Single Game.chd", "Single Game", "Sony - PlayStation"),
        ]
        psx_text = (self.out / "Sony - PlayStation.lpl").read_text()
        self.assertEqual(psx_text, json.dumps(psx_expected, indent=2) + "\n")
        self.assertEqual(list(json.loads(psx_text).keys()), list(psx_expected.keys()))

        arcade_url = f"ps3net://{SERVER}/Roms/Arcade"
        arcade_expected = dict(self.headers["arcade"])
        arcade_expected["scan_content_dir"] = arcade_url
        arcade_expected["items"] = [
            item(f"{arcade_url}/Top Game.zip", "Top Game", "Arcade"),
        ]
        self.assertEqual((self.out / "Arcade.lpl").read_text(),
                         json.dumps(arcade_expected, indent=2) + "\n")

    def test_psxiso_alias(self):
        templates = self.root / "alias_templates"
        share = self.root / "alias_share"
        templates.mkdir()
        share.mkdir()
        header = write_template(templates, "Sony - PlayStation", "cue|chd|pbp|m3u", True, False, "pcsx")
        (share / "Roms" / "Sony - PlayStation").mkdir(parents=True)
        (share / "PSXISO").mkdir()
        (share / "PSXISO" / "Alias Game.chd").write_bytes(b"data")
        out = self.root / "alias_out"
        run(["--templates", str(templates), "--share", str(share), "--server", SERVER,
             "--out", str(out)])
        expected = dict(header)
        expected["scan_content_dir"] = f"ps3net://{SERVER}/PSXISO"
        expected["items"] = [item(f"ps3net://{SERVER}/PSXISO/Alias Game.chd",
                                  "Alias Game", "Sony - PlayStation")]
        self.assertEqual((out / "Sony - PlayStation.lpl").read_text(),
                         json.dumps(expected, indent=2) + "\n")

    def test_only_filter(self):
        run(self.args("--only", "Nintendo - Game Boy,Sony - PlayStation", "--only", "Arcade"))
        self.assertEqual(sorted(p.name for p in self.out.glob("*.lpl")),
                         ["Arcade.lpl", "Nintendo - Game Boy.lpl", "Sony - PlayStation.lpl"])

        out2 = self.root / "out_only"
        run(["--templates", str(self.templates), "--share", str(self.share),
             "--server", SERVER, "--out", str(out2), "--only", "Nintendo - Game Boy"])
        self.assertEqual([p.name for p in out2.glob("*.lpl")], ["Nintendo - Game Boy.lpl"])

    def test_dry_run_writes_nothing(self):
        result = run(self.args("--dry-run"))
        self.assertFalse(self.out.exists())
        self.assertEqual(list(self.root.glob("out*")), [])
        output = result.stdout
        self.assertIn("Nintendo - Game Boy: 4 entries (dry run", output)
        self.assertIn("Tetris (World) (Rev 1) -> "
                      f"ps3net://{SERVER}/Roms/Nintendo - Game Boy/"
                      "Tetris (World) (Rev 1).zip#Tetris (World) (Rev 1).gb", output)
        self.assertIn("skip Nintendo - Super Nintendo Entertainment System:", output)
        self.assertIn("skip Nintendo - Nintendo Entertainment System:", output)

    def test_stdlib_only(self):
        tree = ast.parse(SCRIPT.read_text())
        modules = set()
        for node in ast.walk(tree):
            if isinstance(node, ast.Import):
                modules.update(alias.name.split(".")[0] for alias in node.names)
            elif isinstance(node, ast.ImportFrom):
                if node.module:
                    modules.add(node.module.split(".")[0])
        self.assertLessEqual(modules, sys.stdlib_module_names)


if __name__ == "__main__":
    unittest.main()
