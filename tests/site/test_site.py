#!/usr/bin/env python3
"""Tests of scripts/site.py, the landing page: python3 -I tests/site/test_site.py

The inputs beside this file are saved answers of GitHub's API: release.json (the latest release),
notes.html (its notes, rendered) and readme.html (README.md, rendered).
"""
import importlib.util
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout, redirect_stderr
from unittest import mock

sys.dont_write_bytecode = True  # no scripts/__pycache__ from loading site.py
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
_spec = importlib.util.spec_from_file_location("landing_page", os.path.join(ROOT, "scripts", "site.py"))
site = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(site)

REPO = "HunterBowTen/retroarch-ps3"
GITHUB = "https://github.com/" + REPO


def data(name):
    with open(os.path.join(HERE, name), encoding="utf-8") as f:
        return f.read()


def readme():
    with open(os.path.join(ROOT, "README.md"), encoding="utf-8") as f:
        return f.read()


class Build(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.out = os.path.join(self.tmp.name, "site")
        os.makedirs(self.out)

    def tearDown(self):
        self.tmp.cleanup()

    def build(self, release, notes=""):
        return site.build(readme(), data("readme.html"), release, notes, self.out, REPO)


class Release(Build):
    def setUp(self):
        super().setUp()
        self.release = site.load_release(os.path.join(HERE, "release.json"))
        self.page = self.build(self.release, data("notes.html"))

    def test_files(self):
        for name in ("index.html", "sitemap.xml", "style.css", "video.js", "lightbox.js",
                     "favicon.png", "google13741abffe978e4e.html", "indexnow-key.txt", "img/ICON0.PNG",
                     "de/index.html", "pt-br/index.html", "zh-hant/index.html",
                     "img/menu-xmb.png", "img/menu-ozone.png", "img/library-box-art.png", "img/bezel-nes-crt.png",
                     "img/bezel-snes.png", "img/crt-filter.png", "img/mrboom.png"):
            self.assertTrue(os.path.isfile(os.path.join(self.out, name)), name)
        total = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(self.out) for f in fs)
        self.assertLess(total, 2_500_000)

    def test_both_packages(self):
        down = self.page[self.page.index('id="download"'):self.page.index('id="whats-new"')]
        self.assertIn(f'<a class="button" href="{GITHUB}/releases/download/v0.4.0/retrorsx-0.4.0-full.pkg">'
                      "Download retrorsx-0.4.0-full.pkg</a>", down)
        self.assertIn(f'<a class="button ghost" href="{GITHUB}/releases/download/v0.4.0/retrorsx-0.4.0-portable.pkg">'
                      "Download retrorsx-0.4.0-portable.pkg</a>", down)
        self.assertLess(down.index("Full package"), down.index("Portable package"))
        self.assertIn("<dd>262 MB</dd>", down)
        self.assertIn("<dd>9.0 MB</dd>", down)
        self.assertIn("d67eb58d2a645a232e3af9b062be8c0a6ea8f78d6cc910b20d98f946e92841af", down)
        self.assertIn("9f473dbb442e5aa5b5d4c69acbf53d0755e82ea8a2b3eba912a9257bc59581fb", down)
        self.assertIn("Version 0.4.0, released 31 December 2026", down)
        self.assertIn(site.NEEDS, down)

    def test_hero(self):
        hero = self.page[self.page.index('class="hero"'):self.page.index('id="features"')]
        self.assertIn('<a class="badge" href="#whats-new"><span>New</span> Version 0.4.0</a>', hero)
        self.assertIn("<h1>RetroRSX</h1>", hero)
        self.assertIn(f'href="{GITHUB}/releases/download/v0.4.0/retrorsx-0.4.0-full.pkg">Download 0.4.0</a>', hero)
        self.assertIn('<div class="hero-shot" id="video">', hero)
        self.assertNotIn('src="img/menu-xmb.png"', hero)
        self.assertIn('width="1280" height="720"', hero)
        self.assertNotIn('loading="lazy"', hero)

    def test_whats_new(self):
        news = self.page[self.page.index('id="whats-new"'):self.page.index('id="screenshots"')]
        self.assertIn("<h2>New in 0.4.0</h2>", news)
        self.assertRegex(news, r'<p class="lead">GameCube games now play on the PS3[^<]*</p>\s*<details>')
        self.assertIn("<summary>Every change in this version</summary>", news)
        self.assertIn(">Added</h3>", news)
        self.assertIn(f'<a href="{GITHUB}/releases/tag/v0.4.0">This release on GitHub</a>', news)
        self.assertEqual(news.count("GameCube games now play on the PS3"), 1)

    def test_order(self):
        marks = ['class="hero"', 'id="features"', 'id="download"', 'id="whats-new"', 'id="screenshots"',
                 'id="play-your-first-game"', 'id="guides"', "<footer>"]
        positions = [self.page.index(m) for m in marks]
        self.assertEqual(positions, sorted(positions))

    def test_readme_sections(self):
        body = self.page[self.page.index('id="play-your-first-game"'):self.page.index("<footer>")]
        self.assertIn("Copy the full package to the root of a FAT32 USB drive", body)
        self.assertIn(f'href="{GITHUB}/blob/master/docs/usb-drives.md#folder-layout"', body)
        self.assertIn(f'href="{GITHUB}/blob/master/CONTRIBUTING.md"', body)
        # The README's Notes are the page's own "What you get"
        self.assertNotIn(">Notes</h3>", body)
        self.assertNotIn("CRT Toolset", body)
        self.assertNotIn("License</h2>", body)
        self.assertNotIn('class="anchor"', body)

    def test_features(self):
        part = self.page[self.page.index('id="features"'):self.page.index('id="download"')]
        self.assertEqual(part.count('<article class="feature">'), len(site.HIGHLIGHTS))
        self.assertEqual(part.count("<li><strong>"), len(site.MORE))
        self.assertIn("<strong>47 cores:</strong>", part)

    def test_screenshots_keep_their_shape(self):
        shots = self.page[self.page.index('id="screenshots"'):self.page.index('id="play-your-first-game"')]
        self.assertEqual(shots.count("<figure>"), len(site.SCREENSHOTS))
        self.assertIn('<img src="img/crt-filter.png" alt="The CRT filter: off, scanlines and CRT mask" '
                      'width="816" height="280" loading="lazy">', shots)
        self.assertIn('<img class="pixels" src="img/mrboom.png"', shots)
        for src in re.findall(r'<img\b[^>]*\bsrc="img/([^"]*)"', self.page):
            self.assertTrue(os.path.isfile(os.path.join(self.out, "img", src)), src)

    def test_every_picture_opens_and_is_described(self):
        for tag in re.findall(r"<img\b[^>]*>", self.page):
            if 'class="icon"' in tag:
                continue
            self.assertRegex(tag, r'\balt="[^"]{12,}"', tag)
            self.assertRegex(tag, r'\bwidth="\d+" height="\d+"', tag)
        linked = re.findall(r'<a href="img/([^"]*)"><img\b[^>]*\bsrc="img/([^"]*)"', self.page)
        # The video stands where the hero's screenshot would be
        self.assertEqual(len(linked), len(site.HIGHLIGHTS) + len(site.SCREENSHOTS))
        for href, src in linked:
            self.assertEqual(href, src)

    def test_head(self):
        self.assertIn("<title>RetroRSX: RetroArch for the PS3", self.page)
        self.assertIn('<link rel="canonical" href="https://hunterbowten.github.io/retroarch-ps3/">', self.page)
        self.assertIn('content="https://hunterbowten.github.io/retroarch-ps3/img/menu-xmb.png"', self.page)
        self.assertIn('<meta name="description" content="RetroRSX is a fork of RetroArch for the PlayStation 3: '
                      "47 cores, from the NES", self.page)
        self.assertNotIn("${", self.page)
        self.assertNotIn("](", self.page)

    def test_the_app_for_search_engines(self):
        head = self.page[:self.page.index("</head>")]
        schema = json.loads(re.search(r'<script type="application/ld\+json">(.*?)</script>', head, re.S).group(1))
        self.assertEqual(schema["@type"], "SoftwareApplication")
        self.assertEqual(schema["name"], "RetroRSX")
        self.assertEqual(schema["url"], "https://hunterbowten.github.io/retroarch-ps3/")
        self.assertEqual(schema["softwareVersion"], site.release_info(self.release)["version"])
        self.assertEqual(schema["datePublished"], self.release["published_at"])
        self.assertEqual(schema["downloadUrl"], site.release_info(self.release)["packages"]["full"]["url"])
        self.assertEqual(schema["offers"]["price"], "0")
        self.assertIn(GITHUB, schema["sameAs"])
        self.assertTrue(schema["description"].startswith("RetroRSX is a fork of RetroArch"))

    def test_the_indexnow_key(self):
        # The engines accept 8 to 128 characters of a-z, A-Z, 0-9 and "-", and the file holds only the key.
        with open(os.path.join(self.out, "indexnow-key.txt"), encoding="utf-8") as f:
            self.assertRegex(f.read(), r"\A[A-Za-z0-9-]{8,128}\n?\Z")

    def test_nothing_from_other_hosts(self):
        for tag in re.findall(r"<(?:img|script|link|iframe)\b[^>]*>", self.page):
            for url in re.findall(r'\b(?:src|href)="([^"]*)"', tag):
                if 'rel="canonical"' in tag or 'rel="alternate"' in tag:
                    continue
                self.assertNotRegex(url, r"^(https?:)?//", tag)
        self.assertNotIn("shields.io", self.page)
        self.assertNotIn("camo.githubusercontent", self.page)

    def test_page_without_a_video(self):
        with mock.patch.object(site, "VIDEO_ID", ""):
            page = self.build(self.release, data("notes.html"))
        self.assertNotIn('id="video"', page)
        self.assertNotIn("youtube", page.lower())
        self.assertIn('<div class="hero-shot"><a href="img/menu-xmb.png"', page.replace("\n", ""))
        self.assertIn('<a class="button ghost" href="#features">See what it does</a>', page)

    def test_the_video_of_the_page(self):
        video = self.page[self.page.index('id="video"'):self.page.index('id="features"')]
        self.assertEqual(video.count(f'href="https://youtu.be/{site.VIDEO_ID}"'), 2)
        self.assertIn('src="img/video-poster.jpg"', video)
        self.assertIn(f'data-embed="https://www.youtube-nocookie.com/embed/{site.VIDEO_ID}"', video)
        schema = json.loads(re.search(r'<script type="application/ld\+json">(.*?)</script>', video, re.S).group(1))
        self.assertEqual(schema["description"], site.VIDEO_DESCRIPTION)
        self.assertEqual(schema["thumbnailUrl"], "https://hunterbowten.github.io/retroarch-ps3/img/video-poster.jpg")
        self.assertTrue(os.path.isfile(os.path.join(self.out, "img", "video-poster.jpg")))
        self.assertNotIn("<iframe", self.page)

    def test_video(self):
        poster = os.path.join(site.ROOT, "tests", "site", "release.json")  # any file: only its name is used
        with mock.patch.multiple(site, VIDEO_ID="abc123XYZ_-", VIDEO_TITLE="RetroRSX <trailer>", VIDEO_DESCRIPTION="",
                                 VIDEO_UPLOADED="2026-12-31T10:00:00-08:00", VIDEO_DURATION="PT2M4S",
                                 VIDEO_POSTER=os.path.relpath(poster, site.ROOT)):
            page = self.build(self.release, data("notes.html"))
        video = page[page.index('id="video"'):page.index('id="features"')]
        self.assertIn('href="https://youtu.be/abc123XYZ_-"', video)
        self.assertIn('data-embed="https://www.youtube-nocookie.com/embed/abc123XYZ_-"', video)
        self.assertIn('data-title="RetroRSX &lt;trailer&gt;"', video)
        self.assertIn('<script src="video.js" defer></script>', video)
        schema = json.loads(re.search(r'<script type="application/ld\+json">(.*?)</script>', video, re.S).group(1))
        self.assertEqual(schema["@type"], "VideoObject")
        self.assertEqual(schema["name"], "RetroRSX <trailer>")
        self.assertEqual(schema["embedUrl"], "https://www.youtube-nocookie.com/embed/abc123XYZ_-")
        self.assertEqual(schema["thumbnailUrl"], "https://hunterbowten.github.io/retroarch-ps3/img/release.json")
        self.assertNotIn("description", schema)
        self.assertIn('<a class="button ghost" href="#video">Watch the video</a>', page)
        # The player comes from YouTube only after a click: the page itself loads nothing from it
        self.assertNotIn("<iframe", page)

    def test_the_downloads_beside_the_page_stay(self):
        kept = os.path.join(self.out, "v0.4.0", "files.txt")
        os.makedirs(os.path.dirname(kept))
        for path in (kept, os.path.join(self.out, "versions.txt"), os.path.join(self.out, "img", "old.png")):
            with open(path, "w") as f:
                f.write("x")
        self.build(self.release, data("notes.html"))
        self.assertTrue(os.path.isfile(kept))
        self.assertTrue(os.path.isfile(os.path.join(self.out, "versions.txt")))
        self.assertFalse(os.path.exists(os.path.join(self.out, "img", "old.png")))

    def test_sitemap(self):
        with open(os.path.join(self.out, "sitemap.xml"), encoding="utf-8") as f:
            text = f.read()
        self.assertIn("<loc>https://hunterbowten.github.io/retroarch-ps3/</loc><lastmod>2026-12-31</lastmod>", text)
        self.assertEqual(text.count("<loc>"), len(site.LANGUAGES))
        self.assertIn("<loc>https://hunterbowten.github.io/retroarch-ps3/pt-br/</loc>", text)
        self.assertEqual(text.count('hreflang="pt-BR" href="https://hunterbowten.github.io/retroarch-ps3/pt-br/"'),
                         len(site.LANGUAGES))


class Languages(Build):
    """The page in the other languages: site/i18n/<folder>.json and <folder>.html."""

    def setUp(self):
        super().setUp()
        self.release = site.load_release(os.path.join(HERE, "release.json"))
        self.english = self.build(self.release, data("notes.html"))

    def page(self, folder):
        with open(os.path.join(self.out, folder, "index.html"), encoding="utf-8") as f:
            return f.read()

    def test_every_language_has_its_page(self):
        english = site.english_texts(site.readme_description(readme()))
        for folder, hreflang, name in site.LANGUAGES[1:]:
            page, texts = self.page(folder), site.load_texts(folder, english)
            self.assertIn(f'<html lang="{hreflang}">', page, folder)
            self.assertIn(f"<title>{site.esc(texts['page_title'])}</title>", page, folder)
            self.assertIn(f'<link rel="canonical" href="https://hunterbowten.github.io/retroarch-ps3/{folder}/">', page)
            self.assertNotEqual(texts["page_title"], english["page_title"], folder)
            self.assertNotIn("${", page, folder)
            self.assertNotRegex(page, r"\{[a-z_]+\}", folder)
            self.assertIn(f'aria-current="true">{name}</a>', page, folder)
            schema = json.loads(re.search(r'<script type="application/ld\+json">(.*?)</script>', page, re.S).group(1))
            self.assertEqual(schema["inLanguage"], hreflang)
            self.assertEqual(schema["url"], f"https://hunterbowten.github.io/retroarch-ps3/{folder}/")
            self.assertEqual(schema["description"], texts["description"])

    def test_a_language_page_finds_the_sites_files(self):
        page = self.page("de")
        self.assertIn('<link rel="stylesheet" href="../style.css">', page)
        self.assertIn('<script src="../lightbox.js" defer></script>', page)
        self.assertIn('src="../img/ICON0.PNG"', page)
        self.assertIn('<a href=".././" lang="en" hreflang="en">English</a>', page)
        self.assertIn('<a href="../fr/" lang="fr" hreflang="fr">Français</a>', page)
        self.assertIn(' href="#video"', page)                         # links inside the page stay
        self.assertEqual(page.count("<div"), page.count("</div>"))
        self.assertIn('href="https://github.com/HunterBowTen/retroarch-ps3/releases"', page)
        for url in re.findall(r'\b(?:src|href)="(\.\./[^"#]*)"', page):  # and every file is there
            target = os.path.normpath(os.path.join(self.out, "de", url))
            self.assertTrue(os.path.exists(target), url)

    def test_the_translations_are_of_this_readme(self):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(site.check_languages(readme()), 0, out.getvalue())
        self.assertNotIn('<section class="readme" lang="en">', self.page("ko"))

    def test_a_language_pages_pictures_open_in_the_viewer(self):
        with open(os.path.join(self.out, "lightbox.js"), encoding="utf-8") as f:
            self.assertIn('a[href^="../img/"]', f.read())

    def test_the_language_menu_and_the_script_for_the_browsers_language(self):
        for page, prefix in ((self.english, ""), (self.page("ja"), "../")):
            head = page[:page.index("</head>")]
            self.assertIn(f'<script src="{prefix}lang.js"></script>', head)   # not deferred: it runs before the page shows
            self.assertLess(head.rindex('rel="alternate"'), head.index("lang.js"))  # and reads the versions above it
            menu = page[page.index('<details class="lang-menu">'):page.index("</details>")]
            self.assertLess(page.index('<details class="lang-menu">'), page.index("<h1>"))
            self.assertEqual(len(re.findall(r'<a href="[^"]+" lang="[^"]+" hreflang="[^"]+"', menu)), len(site.LANGUAGES))
        self.assertIn("<span>日本語</span>", self.page("ja"))
        self.assertIn('hreflang="ja" aria-current="true">日本語</a>', self.page("ja"))
        self.assertTrue(os.path.exists(os.path.join(self.out, "lang.js")))

    @unittest.skipUnless(shutil.which("node"), "node is not installed")  # a node script; CI's runners have node
    def test_where_the_english_page_sends_a_browser(self):
        result = subprocess.run(["node", "--test", os.path.join(os.path.dirname(os.path.abspath(__file__)), "lang.test.js")],
                                capture_output=True, text=True, encoding="utf-8", timeout=60,
                                env={**os.environ, "LANG_JS": os.path.join(site.TEMPLATE_DIR, "lang.js")})
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_every_page_names_the_others(self):
        for page in (self.english, self.page("ja")):
            links = re.findall(r'<link rel="alternate" hreflang="([^"]+)" href="([^"]+)">', page)
            self.assertEqual(len(links), len(site.LANGUAGES) + 1)
            self.assertIn(("x-default", "https://hunterbowten.github.io/retroarch-ps3/"), links)
            self.assertIn(("zh-Hant", "https://hunterbowten.github.io/retroarch-ps3/zh-hant/"), links)
        self.assertIn('<a href="de/" lang="de" hreflang="de">Deutsch</a>', self.english)
        self.assertIn('<a href="./" lang="en" hreflang="en" aria-current="true">English</a>', self.english)

    def test_the_notes_stay_english_and_say_so(self):
        page = self.page("es")
        self.assertIn('<p class="lead" lang="en">', page)
        self.assertNotIn('<p class="lead" lang="en">', self.english)

    def test_sections_of_an_older_readme_are_shown_in_english(self):
        with mock.patch.object(site, "readme_source", return_value="0" * 16), redirect_stderr(io.StringIO()) as err:
            self.build(self.release, data("notes.html"))
        self.assertIn("show them in English", err.getvalue())
        page = self.page("fr")
        self.assertIn('<section class="readme" lang="en">', page)
        self.assertIn("Play your first game", page)
        self.assertIn(f"<title>{site.esc(site.load_texts('fr', site.english_texts('x'))['page_title'])}</title>", page)

    def test_translated_sections_link_to_the_latest_packages(self):
        info = site.release_info(self.release)
        old = '<a href="https://github.com/o/r/releases/latest/download/retrorsx-0.0.1-portable.pkg">x</a>'
        self.assertEqual(site.current_downloads(old, info), f'<a href="{info["packages"]["portable"]["url"]}">x</a>')
        self.assertEqual(site.current_downloads(old, None), old)

    def test_a_translation_keeps_the_names_and_tags(self):
        english = site.english_texts("d")
        broken = json.loads(json.dumps(english))
        broken["ui"]["version"] = "Version"
        problems = []
        site.same_shape(english, broken, "", problems)
        self.assertEqual(problems, ["ui.version: its {names} or tags differ from the English ones"])

    def test_dates(self):
        with mock.patch.object(site, "_t", {"months": [f"m{i}" for i in range(1, 13)], "date": "{year}/{month}/{day}"}):
            self.assertEqual(site.local_date("2027-01-05T10:00:00Z"), "2027/m1/5")
            self.assertEqual(site.local_date(""), "")


class NoRelease(Build):
    def test_page(self):
        page = self.build(None)
        self.assertIn('<p class="button disabled">No release yet</p>', page)
        self.assertIn(f'href="{GITHUB}/releases">See the releases</a>', page)
        self.assertNotIn('id="whats-new"', page)
        self.assertNotIn('class="badge"', page)
        schema = json.loads(re.search(r'<script type="application/ld\+json">(.*?)</script>', page, re.S).group(1))
        self.assertEqual(schema["@type"], "SoftwareApplication")
        for key in ("softwareVersion", "datePublished", "downloadUrl"):
            self.assertNotIn(key, schema)

    def test_empty_answers(self):
        for text in ("", "{}", '{"message": "Not Found"}'):
            path = os.path.join(self.tmp.name, "release.json")
            with open(path, "w") as f:
                f.write(text)
            self.assertIsNone(site.load_release(path))
        self.assertIsNone(site.load_release(os.path.join(self.tmp.name, "missing.json")))

    def test_release_without_packages(self):
        page = self.build({"tag_name": "v1.0.0", "html_url": GITHUB + "/releases/tag/v1.0.0", "assets": []})
        self.assertIn(f'<a class="button" href="{GITHUB}/releases/tag/v1.0.0">Download v1.0.0</a>', page)
        self.assertIn("No notes for this version.", page)


class Parts(unittest.TestCase):
    def test_release_fields(self):
        info = site.release_info({
            "tag_name": "v1.2.3", "published_at": "2027-01-05T10:00:00Z", "html_url": "u",
            "assets": [
                {"name": "retrorsx-1.2.3-portable.pkg", "size": 1536, "browser_download_url": "p"},
                {"name": "notes.txt", "size": 1, "browser_download_url": "n"},
                {"name": "retrorsx-1.2.3-full.pkg", "size": 5 * 1024 ** 3, "digest": "sha256:abc",
                 "browser_download_url": "f"},
                {"name": "retrorsx-1.2.3-other.pkg", "size": 1, "browser_download_url": "o"},
            ]})
        self.assertEqual(info["version"], "1.2.3")
        self.assertEqual(info["date"], "5 January 2027")
        self.assertEqual(sorted(info["packages"]), ["full", "portable"])
        self.assertEqual(info["packages"]["full"], {"name": "retrorsx-1.2.3-full.pkg", "url": "f",
                                                    "size": "5.0 GB", "sha256": "abc"})
        self.assertEqual(info["packages"]["portable"]["size"], "1.5 KB")
        self.assertEqual(info["packages"]["portable"]["sha256"], "")

    def test_sizes(self):
        self.assertEqual(site.human_size(900), "900 bytes")
        self.assertEqual(site.human_size(275086976), "262 MB")
        self.assertEqual(site.human_size(9472576), "9.0 MB")

    def test_description(self):
        text = "# T\n\n[![b][i]][l]\n\nA fork of [RetroArch](https://x) for\nthe **PS3**.\n\nSecond.\n"
        self.assertEqual(site.readme_description(text), "A fork of RetroArch for the PS3.")
        self.assertEqual(site.readme_description("# T\n"), "")

    def test_lead(self):
        self.assertEqual(site.split_lead('<p dir="auto">New <b>things</b>.</p>\n<ul><li>a</li></ul>'),
                         ("New <b>things</b>.", "\n<ul><li>a</li></ul>"))
        self.assertEqual(site.split_lead("<ul><li>a</li></ul>"), ("", "<ul><li>a</li></ul>"))

    def test_rewrite_paths(self):
        copies = set()
        out = site.rewrite_paths('<a href="docs/cores.md#arcade">a</a> <a href="#x">b</a> <a href="https://e.org/">c</a> '
                                 '<a href="LICENSE">d</a> <img src="docs/screenshots/menu-xmb.png"> '
                                 '<a href="/HunterBowTen/other">e</a>', REPO, copies)
        self.assertIn(f'href="{GITHUB}/blob/master/docs/cores.md#arcade"', out)
        self.assertIn('href="#x"', out)
        self.assertIn('href="https://e.org/"', out)
        self.assertIn(f'href="{GITHUB}/blob/master/LICENSE"', out)
        self.assertIn('src="img/menu-xmb.png"', out)
        self.assertIn('href="https://github.com/HunterBowTen/other"', out)
        self.assertEqual(copies, {"docs/screenshots/menu-xmb.png"})

    def test_external_image_refused(self):
        with self.assertRaises(site.Error):
            site.prepare_fragment('<p><img src="https://img.shields.io/x.svg"></p>', REPO)

    def test_strip_section(self):
        html_ = ('<div class="markdown-heading"><h2 id="a">A</h2></div><p>one</p>'
                 '<div class="markdown-heading"><h3 id="n">Notes</h3><a class="anchor" href="#n">x</a></div><ul><li>n</li></ul>'
                 '<div class="markdown-heading"><h2 id="b">B</h2></div><p>two</p>')
        out = site.strip_section(html_, "notes")
        self.assertIn("<p>one</p>", out)
        self.assertIn("<p>two</p>", out)
        self.assertNotIn("<li>n</li>", out)
        self.assertNotIn("Notes", out)
        self.assertEqual(site.strip_section("<p>x</p>", "Notes"), "<p>x</p>")

    def test_sections_missing(self):
        with self.assertRaises(site.Error) as e:
            site.readme_sections("<h2>Other</h2><p>x</p>")
        self.assertIn("Play your first game", str(e.exception))


class Repository(unittest.TestCase):
    """What the page takes from the repository is still there."""

    def test_readme_has_the_sections(self):
        headings = re.findall(r"^#{2,3} (.+)$", readme(), re.M)
        for name in site.SECTIONS + (site.LEFT_OUT,):
            self.assertIn(name, headings)

    def test_number_of_cores_matches_the_readme(self):
        self.assertIn(site.CORES, readme(), "README.md and CORES in scripts/site.py name different numbers of cores")

    def test_pictures_exist(self):
        for path in site.copied():
            self.assertTrue(os.path.isfile(os.path.join(site.ROOT, path)), path)
        for name in site.STATIC + ("index.html",):
            self.assertTrue(os.path.isfile(os.path.join(site.TEMPLATE_DIR, name)), name)

    def test_no_video_without_its_poster(self):
        if site.VIDEO_ID:
            self.assertTrue(os.path.isfile(os.path.join(site.ROOT, site.VIDEO_POSTER)), site.VIDEO_POSTER)
            self.assertRegex(site.VIDEO_ID, r"^[\w-]{11}$")
            for value in (site.VIDEO_TITLE, site.VIDEO_DESCRIPTION, site.VIDEO_UPLOADED, site.VIDEO_DURATION):
                self.assertTrue(value)

    def test_command_line(self):
        with tempfile.TemporaryDirectory() as tmp:
            out, err = io.StringIO(), io.StringIO()
            with redirect_stdout(out), redirect_stderr(err):
                code = site.main(["--out", os.path.join(tmp, "site")])
            self.assertEqual((code, err.getvalue()), (0, ""))
            self.assertIn("release v0.4.0", out.getvalue())
            self.assertTrue(os.path.isfile(os.path.join(tmp, "site", "index.html")))
            with redirect_stdout(out), redirect_stderr(err):
                code = site.main(["--readme-html", os.path.join(tmp, "none.html"), "--out", os.path.join(tmp, "s2")])
            self.assertEqual(code, 1)
            self.assertIn("site.py:", err.getvalue())


if __name__ == "__main__":
    unittest.main()
