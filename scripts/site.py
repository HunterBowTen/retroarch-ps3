#!/usr/bin/env python3
"""Build RetroRSX's landing page, the front page of the GitHub Pages site.

    python3 -I scripts/site.py                  an offline preview in build/site, from tests/site
    scripts/ci/landing-page.sh SITE             the real page, from the latest release (needs gh)

The page is written INTO the output folder, beside the files the menu downloads
(scripts/ci/downloads-site.sh): nothing else in the folder is touched.
"""
import argparse
import datetime
import hashlib
import html
import json
import os
import re
import shutil
import string
import struct
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TEMPLATE_DIR = os.path.join(ROOT, "site")
TESTDATA = os.path.join(ROOT, "tests", "site")
REPO = os.environ.get("GITHUB_REPOSITORY") or "HunterBowTen/retroarch-ps3"
BRANCH = "master"

TITLE = "RetroRSX"
PAGE_TITLE = "RetroRSX: RetroArch for the PS3, with box art, GameCube and Nintendo 64"
PSX_PLACE = "https://www.psx-place.com/resources/retrorsx.1961/"
# The README's sections the page repeats, and the part of them it leaves out (the page has its own).
SECTIONS = ("Play your first game", "Guides")
LEFT_OUT = "Notes"
NEEDS = "For a PS3 with custom firmware (CFW) or HEN."
HERO_SHOT = ("docs/screenshots/menu-xmb.png", "RetroRSX's XMB menu on a PS3: Load Core, Load Content, PS3 Net Server, Playlists")
FEATURES_LEAD = ("Everything RetroArch does on a PS3, set up to work from the first start: your games in a list "
                 "per system, with their covers, and cores that run at full speed.")
HIGHLIGHTS = (
    ("docs/screenshots/menu-ozone.png", "Your games, sorted by system",
     "Copy games to a ROMS folder on a USB drive and every system gets a list of its own in the menu. "
     "Browse them in the modern Ozone menu, or switch to the PS3-style XMB without leaving your game.",
     "The Ozone menu: the Main Menu beside the lists of PlayStation, Super Nintendo, Mega Drive and Game Boy games"),
    ("docs/screenshots/library-box-art.png", "Box art as you browse",
     "Covers and title screens are downloaded while you scroll through a list. Nothing to set up, "
     "and nothing to copy to the drive by hand.",
     "A system's game list in the XMB menu, with a game's cover and its title screen"),
    ("docs/screenshots/bezel-nes-crt.png", "The picture of an old TV",
     "A CRT filter drawn by the PS3's graphics chip adds scanlines or a CRT mask, and bezels fill the black "
     "bars with the console's artwork. On a real tube TV, a steadier 480i picture flickers less.",
     "An NES game inside NES artwork, drawn with the CRT filter"),
)
# The number of cores, as the README states it: tests/site/test_site.py fails when they differ.
CORES = "47 cores"
MORE = (
    (CORES + ":", "consoles, handhelds, arcade machines, computers and game engines, all in the full package."),
    ("GameCube:", "discs start from RetroRSX's own game list, and lighter games reach full speed."),
    ("Nintendo 64:", "a core of its own, built in. Nothing else to install."),
    ("PlayStation at full speed:", "a working recompiler, and a DualShock in both ports from the start."),
    ("Dreamcast:", "an experimental core with a recompiler. It needs your own BIOS."),
    ("DOS on a controller:", "a recompiler makes games many times faster, and no keyboard is needed."),
    ("NTFS and exFAT drives:", "games on large USB drives, files over 4 GB included."),
    ("Games over the network:", "play from a ps3netsrv share on a computer at home."),
    ("Save states and rewind:", "save anywhere, play backwards, and resume where you left off."),
    ("Online:", "Netplay, RetroAchievements, and cores, BIOS files and languages downloaded from the menu."),
    ("Beside RetroArch:", "installs next to the official version, with its own cores, settings and saves."),
    ("Your old saves:", "in-game saves from RetroArch PSX CE are picked up when you start a game."),
)
SCREENSHOTS = (
    ("docs/screenshots/bezel-snes.png", "A bezel for every one of 15 systems, downloaded on first use"),
    ("docs/screenshots/crt-filter.png", "The CRT filter: off, scanlines and CRT mask"),
    ("docs/screenshots/nes-fceumm-crt.png", "An NES game with the CRT filter"),
    ("docs/screenshots/mrboom.png", "Mr.Boom, the free game in the full package, for up to 8 players"),
    ("docs/screenshots/quake2-vitaquake2.png", "The Quake II engine on a PS3"),
    ("docs/screenshots/psx-pcsx.png", "PlayStation test patterns at full speed"),
)
PACKAGES = (
    ("full", "Full package", "The menu and every core, ready to play. Recommended."),
    ("portable", "Portable package", "The menu only. Download the cores you want from Online Updater."),
)
# The video: set VIDEO_ID to the part of the YouTube address after "v=", fill in the rest and save the
# poster (1280x720) as site/video-poster.jpg. The video takes the place of HERO_SHOT at the top of the page and
# plays there from YouTube after a click. Empty: the page has no video and shows HERO_SHOT.
VIDEO_ID = "LyGFEV59Muk"
VIDEO_TITLE = "RetroRSX 0.4.0 | GameCube on the PS3, and 40 Years of Games in One App (Overview)"
VIDEO_DESCRIPTION = ("An overview of RetroRSX 0.4.0, a free, open-source release of RetroArch for the PlayStation 3: "
                     "47 cores, from the arcade and the NES to the Nintendo 64 and the GameCube, set up to work from "
                     "the first start.")
VIDEO_UPLOADED = "2026-12-31T11:54:09-08:00"
VIDEO_DURATION = "PT1M29S"
VIDEO_PLAY_LABEL = "Play the RetroRSX 0.4.0 overview"
VIDEO_LINK_LABEL = "Watch the RetroRSX 0.4.0 overview on YouTube"
VIDEO_POSTER = "site/video-poster.jpg"
ICON = "assets/ICON0.PNG"
# The google file proves to Google Search Console that the site is ours: it must stay on the site.
# indexnow-key.txt is the IndexNow key (public by design): the pages workflow sends it to Bing, Yandex,
# Naver and Seznam with the page's address after a deploy, and they read this file to check it.
STATIC = ("style.css", "lightbox.js", "lang.js", "video.js", "favicon.png", "google13741abffe978e4e.html",
          "indexnow-key.txt")
# What search engines and AI assistants read about the app (schema.org's SoftwareApplication).
APP_CATEGORY = "GameApplication"
APP_SYSTEM = "PlayStation 3 with custom firmware (CFW) or HEN"
APP_LICENSE = "https://www.gnu.org/licenses/gpl-3.0.html"
# The page's languages: its folder on the site (English is the root), what search engines read
# (hreflang) and the language's name in itself. Every language but English has site/i18n/<folder>.json,
# the page's texts, and site/i18n/<folder>.html, the README's SECTIONS; docs/releasing.md says how
# to add one or to translate a text that changed.
LANGUAGES = (
    ("en", "en", "English"), ("uk", "uk", "Українська"), ("de", "de", "Deutsch"), ("fr", "fr", "Français"),
    ("es", "es", "Español"), ("it", "it", "Italiano"), ("pt-pt", "pt-PT", "Português (Portugal)"),
    ("pt-br", "pt-BR", "Português (Brasil)"), ("pl", "pl", "Polski"), ("cs", "cs", "Čeština"),
    ("nl", "nl", "Nederlands"), ("ru", "ru", "Русский"), ("ja", "ja", "日本語"), ("ko", "ko", "한국어"),
    ("zh-hans", "zh-Hans", "简体中文"), ("zh-hant", "zh-Hant", "繁體中文"), ("vi", "vi", "Tiếng Việt"),
    ("fil", "fil", "Filipino"), ("id", "id", "Bahasa Indonesia"),
)
I18N_DIR = os.path.join(TEMPLATE_DIR, "i18n")
# The page's own words, in English. A name that ends in _html holds tags; {names} are filled in.
UI = {
    "download": "Download",
    "download_named": "Download {name}",
    "no_release": "No release yet",
    "first_release_html": 'The first version will be on the <a href="{releases}">Releases page</a>.',
    "version": "Version {version}",
    "version_released": "Version {version}, released {date}",
    "all_releases": "All releases",
    "psx_place": "RetroRSX on PSX-Place",
    "size": "Size",
    "new_in": "New in {version}",
    "every_change": "Every change in this version",
    "no_notes": "No notes for this version.",
    "release_on_github": "This release on GitHub",
    "new": "New",
    "see_releases": "See the releases",
    "watch_video": "Watch the video",
    "see_features": "See what it does",
    "free": "Free and open source.",
    "what_you_get": "What you get",
    "and_more": "And more",
    "screenshots": "Screenshots",
    "languages": "Languages",
    "footer_license_html": 'Free software under the <a href="{license}">GNU GPL v3</a>; each core keeps its own licence. '
                           '<a href="{repo}">Source on GitHub</a> · <a href="{credits}">Credits</a>',
    "footer_legal": "It comes with no BIOS files and no games, apart from the free Mr.Boom. An independent build, "
                    "not affiliated with libretro or Sony Interactive Entertainment. RetroArch is a trademark of libretro.",
}
MONTHS = ("January", "February", "March", "April", "May", "June", "July", "August", "September", "October",
          "November", "December")
DATE = "{day} {month} {year}"


class Error(Exception):
    pass


_t = {}  # the texts of the page being written: english_texts(), or a language's load_texts()


def english_texts(description):
    """Every text of the page, in the shape of site/i18n/<folder>.json."""
    return {
        "page_title": PAGE_TITLE,
        "description": description,
        "needs": NEEDS,
        "hero_alt": HERO_SHOT[1],
        "features_lead": FEATURES_LEAD,
        "highlights": [{"title": title, "text": text, "alt": alt} for _, title, text, alt in HIGHLIGHTS],
        "more": [{"title": title, "text": text} for title, text in MORE],
        "screenshots": [caption for _, caption in SCREENSHOTS],
        "packages": {kind: {"title": title, "text": text} for kind, title, text in PACKAGES},
        "video_play_label": VIDEO_PLAY_LABEL,
        "video_link_label": VIDEO_LINK_LABEL,
        "ui": dict(UI),
        "months": list(MONTHS),
        "date": DATE,
    }


def marks(text):
    """A text's {names} and tags: a translation has the same ones."""
    return sorted(re.findall(r"\{\w+\}|<[^>]+>", text))


def same_shape(english, other, where, problems):
    if isinstance(english, str):
        if not isinstance(other, str) or not other.strip():
            problems.append(f"{where}: empty or not a text")
        elif marks(english) != marks(other):
            problems.append(f"{where}: its {{names}} or tags differ from the English ones")
    elif isinstance(english, list):
        if not isinstance(other, list) or len(other) != len(english):
            problems.append(f"{where}: needs {len(english)} items")
        else:
            for i, item in enumerate(english):
                same_shape(item, other[i], f"{where}[{i}]", problems)
    else:
        if not isinstance(other, dict):
            problems.append(f"{where}: missing")
            return
        for key, value in english.items():
            same_shape(value, other.get(key), f"{where}.{key}" if where else key, problems)
        for key in other:
            if key not in english:
                problems.append(f"{where}.{key}: not in the English texts")


def load_texts(folder, english):
    path = os.path.join(I18N_DIR, folder + ".json")
    try:
        with open(path, encoding="utf-8") as f:
            texts = json.load(f)
    except (OSError, ValueError) as e:
        raise Error(f"{os.path.relpath(path, ROOT)}: {e}")
    problems = []
    same_shape(english, texts, "", problems)
    # The number of cores is in the README, in CORES and in every language's first "more" line.
    number = re.match(r"\d+", CORES)
    if number and not problems and number.group(0) not in texts["more"][0]["title"]:
        problems.append(f"more[0].title: does not say {number.group(0)} (cores)")
    if problems:
        raise Error(f"{os.path.relpath(path, ROOT)}: " + "; ".join(problems[:8]))
    return texts


def ui(key, **values):
    """One of the page's own words in the page's language, ready for HTML."""
    text = _t["ui"][key]
    if not key.endswith("_html"):
        text = esc(text)
    for name, value in values.items():
        text = text.replace("{%s}" % name, esc(value))
    return text


def local_date(iso):
    """A release's day as the page's language writes it: 31 December 2026."""
    if not re.match(r"\d{4}-\d{2}-\d{2}", iso or ""):
        return ""
    year, month, day = int(iso[:4]), int(iso[5:7]), int(iso[8:10])
    return (_t["date"].replace("{day}", str(day)).replace("{month}", _t["months"][month - 1])
            .replace("{year}", str(year)))


def readme_source(markdown):
    """A mark of the English text of SECTIONS (without LEFT_OUT): it changes when a translation is out of date."""
    kept, keep, skip = [], False, False
    for line in markdown.splitlines():
        if line.startswith("## "):
            keep, skip = line[3:].strip() in SECTIONS, False
        elif line.startswith("### "):
            skip = line[4:].strip().lower() == LEFT_OUT.lower()
        if keep and not skip and line.strip():
            # A link to a release's file names the version: a new release is not a new text.
            kept.append(re.sub(r"/releases/[^)\s]*", "/releases/", " ".join(line.split())))
    return hashlib.sha256("\n".join(kept).encode("utf-8")).hexdigest()[:16]


def load_sections(folder, source):
    """A language's copy of the README's SECTIONS, or None when the README changed since it was translated."""
    path = os.path.join(I18N_DIR, folder + ".html")
    try:
        with open(path, encoding="utf-8") as f:
            text = f.read()
    except OSError as e:
        raise Error(f"{os.path.relpath(path, ROOT)}: {e}")
    m = re.match(r"\s*<!--.*?\bsource (\w+).*?-->", text, re.S)
    if not m:
        raise Error(f"{os.path.relpath(path, ROOT)}: its first line must say which README it was translated from")
    starts = [h.start() for h in re.finditer(r'(?:<div class="markdown-heading"[^>]*>\s*)?<h2\b', text)]
    if len(starts) != len(SECTIONS):
        raise Error(f"{os.path.relpath(path, ROOT)}: needs {len(SECTIONS)} sections (h2), has {len(starts)}")
    if m.group(1) != source:
        return None
    return [text[a:b].strip() for a, b in zip(starts, starts[1:] + [len(text)])]


def current_downloads(fragment, info):
    """A translated section links to the packages of the release it was written for: point them at this one."""
    def latest(m):
        pkg = ((info or {}).get("packages") or {}).get(m.group(1).lower())
        return f'href="{esc(pkg["url"])}"' if pkg else m.group(0)

    return re.sub(r'href="https://github\.com/[^"]*/releases/[^"]*-(\w+)\.pkg"', latest, fragment)


def in_folder(page):
    """A language's page is one folder down: its own files (style, scripts, pictures) are one up."""
    return re.sub(r'\b(src|href)="(?!#|/|[a-z][a-z0-9+.-]*:)([^"]*)"', r'\1="../\2"', page, flags=re.I)


def copied():
    paths = (ICON, HERO_SHOT[0]) + tuple(p for p, *_ in HIGHLIGHTS) + tuple(p for p, _ in SCREENSHOTS)
    return paths + ((VIDEO_POSTER,) if VIDEO_ID else ())


def site_url(repo):
    owner, name = repo.split("/", 1)
    return f"https://{owner.lower()}.github.io/{name}/"


def repo_url(repo):
    return f"https://github.com/{repo}"


def esc(value):
    return html.escape(str(value), quote=True)


def plain(fragment):
    return html.unescape(re.sub(r"<[^>]+>", "", fragment)).strip()


def load_release(path):
    if not path or not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        text = f.read().strip()
    data = json.loads(text) if text else {}
    if not isinstance(data, dict) or not data.get("tag_name"):
        return None
    return data


def human_size(size):
    """As GitHub's release page shows it: 1 MB is 1024 KB."""
    size = float(size)
    if size < 1024:
        return f"{int(size)} bytes"
    for unit in ("KB", "MB", "GB"):
        size /= 1024.0
        if size < 1024 or unit == "GB":
            return f"{size:.0f} {unit}" if size >= 100 else f"{size:.1f} {unit}"
    return ""


def human_date(iso):
    if not iso:
        return ""
    day = datetime.datetime.strptime(iso[:10], "%Y-%m-%d").date()
    return f"{day.day} {day.strftime('%B')} {day.year}"


def release_info(release):
    tag = str(release.get("tag_name") or "")
    packages = {}
    for asset in release.get("assets") or []:
        name = str(asset.get("name", ""))
        if not name.lower().endswith(".pkg"):
            continue
        kind = next((k for k, *_ in PACKAGES if f"-{k}." in name.lower()), None)
        if kind is None or kind in packages:
            continue
        digest = str(asset.get("digest") or "")
        packages[kind] = {
            "name": name,
            "url": str(asset.get("browser_download_url") or ""),
            "size": human_size(asset["size"]) if asset.get("size") is not None else "",
            "sha256": digest[len("sha256:"):] if digest.startswith("sha256:") else "",
        }
    return {
        "tag": tag,
        "version": tag[1:] if tag[:1] in ("v", "V") else tag,
        "date": human_date(str(release.get("published_at") or "")),
        "published": str(release.get("published_at") or ""),
        "url": str(release.get("html_url") or ""),
        "packages": {k: p for k, p in packages.items() if p["url"]},
    }


def readme_description(markdown):
    """The README's first paragraph of plain text, without its Markdown."""
    lines = []
    for line in markdown.splitlines():
        s = line.strip()
        if not s:
            if lines:
                break
            continue
        if not lines and s.startswith(("<", ">", "#", "!", "[", "|", "-", "*", "`")):
            continue
        lines.append(s)
    text = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", " ".join(lines))
    return re.sub(r"[*`]", "", text).strip()


def sitemap(url, release):
    day = str((release or {}).get("published_at") or "")[:10]
    lastmod = f"<lastmod>{esc(day)}</lastmod>" if re.fullmatch(r"\d{4}-\d{2}-\d{2}", day) else ""
    pages = [(hreflang, url + ("" if folder == "en" else folder + "/")) for folder, hreflang, _ in LANGUAGES]
    # Every language's page names all the others, as search engines ask (hreflang).
    others = "".join(f'<xhtml:link rel="alternate" hreflang="{esc(h)}" href="{esc(u)}"/>' for h, u in pages)
    others += f'<xhtml:link rel="alternate" hreflang="x-default" href="{esc(url)}"/>'
    return ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" '
            'xmlns:xhtml="http://www.w3.org/1999/xhtml">\n'
            + "".join(f"<url><loc>{esc(u)}</loc>{lastmod}{others}</url>\n" for _, u in pages) +
            "</urlset>\n")


def slug(text):
    text = re.sub(r"[^\w\- ]", "", plain(text).lower())
    return text.replace(" ", "-")


def heading_ids(fragment):
    fragment = re.sub(r'<a\b[^>]*\bclass="anchor"[^>]*>.*?</a>', "", fragment, flags=re.S)
    fragment = re.sub(r'\bid="user-content-([^"]*)"', r'id="\1"', fragment)

    def add_id(m):
        attrs, text = m.group(2), m.group(3)
        if re.search(r"\bid=", attrs):
            return m.group(0)
        return f'<h{m.group(1)} id="{esc(slug(text))}"{attrs}>{text}</h{m.group(1)}>'

    return re.sub(r"<h([1-6])\b([^>]*)>(.*?)</h\1>", add_id, fragment, flags=re.S)


IMAGE_TYPES = (".png", ".jpg", ".jpeg", ".gif", ".webp", ".svg")


def rewrite_paths(fragment, repo, copies=None):
    """Links to the repository's files go to GitHub; its pictures are copied into img/."""
    if copies is None:
        copies = set()

    def target(url, is_src):
        if not url or url.startswith(("#", "mailto:", "data:")) or re.match(r"^[a-z][a-z0-9+.-]*://", url, re.I):
            return url
        if url.startswith("//"):
            return url
        if url.startswith("/"):
            return "https://github.com" + url
        path, sep, frag = url.partition("#")
        path = os.path.normpath(path[2:] if path.startswith("./") else path).replace(os.sep, "/")
        if path in copied() or (path.lower().endswith(IMAGE_TYPES) and os.path.isfile(os.path.join(ROOT, path))):
            copies.add(path)
            return "img/" + os.path.basename(path)
        kind = "raw" if is_src else "blob"
        return f"{repo_url(repo)}/{kind}/{BRANCH}/{path}{sep}{frag}"

    def attr(m):
        name, quote, url = m.group(1), m.group(2), m.group(3)
        new = target(html.unescape(url), name.lower() == "src")
        return f"{name}={quote}{esc(new)}{quote}"

    return re.sub(r'\b(href|src)=(["\'])(.*?)\2', attr, fragment, flags=re.I)


def lazy_images(fragment):
    def fix(m):
        tag = m.group(0)
        if "loading=" not in tag:
            tag = tag[:-1].rstrip("/").rstrip() + ' loading="lazy">'
        return tag

    return re.sub(r"<img\b[^>]*>", fix, fragment)


def external_images(fragment):
    return [src for src in re.findall(r'<img\b[^>]*\bsrc="([^"]*)"', fragment)
            if re.match(r"^(https?:)?//", src)]


HEADING = r'(<div class="markdown-heading"[^>]*>\s*)?<h([1-6])\b[^>]*>(.*?)</h\2>(?(1)(?:\s*<a\b[^>]*>.*?</a>)?\s*</div>)'


def readme_sections(readme_html, names=SECTIONS):
    starts = []
    for m in re.finditer(r'(?:<div class="markdown-heading"[^>]*>\s*)?<h2\b[^>]*>(.*?)</h2>', readme_html, re.S):
        starts.append((m.start(), plain(m.group(1))))
    sections = {}
    for i, (start, title) in enumerate(starts):
        end = starts[i + 1][0] if i + 1 < len(starts) else len(readme_html)
        sections[title] = readme_html[start:end].strip()
    missing = [n for n in names if n not in sections]
    if missing:
        raise Error(f"README has no section {', '.join(missing)} (its sections: {', '.join(sections) or 'none'})")
    return {n: sections[n] for n in names}


def strip_section(fragment, title):
    """Without the heading `title` and what follows it, up to the next heading of its level or above."""
    for m in re.finditer(HEADING, fragment, re.S):
        if plain(m.group(3)).lower() != title.lower():
            continue
        nxt = re.compile(r"(?:<div class=\"markdown-heading\"[^>]*>\s*)?<h([1-%d])\b" % int(m.group(2)))
        after = nxt.search(fragment, m.end())
        end = after.start() if after else len(fragment)
        return (fragment[:m.start()] + fragment[end:]).strip()
    return fragment.strip()


def prepare_fragment(fragment, repo, ids=True, copies=None):
    if ids:
        fragment = heading_ids(fragment)
    out = lazy_images(rewrite_paths(fragment, repo, copies))
    bad = external_images(out)
    if bad:
        raise Error("the page may not load images from other hosts: " + ", ".join(bad))
    return out


def image_size(path):
    with open(os.path.join(ROOT, path), "rb") as f:
        head = f.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        raise Error(f"{path} is not a PNG file")
    return struct.unpack(">II", head[16:24])


def image(path, alt, lazy=True):
    width, height = image_size(path)
    name = esc(os.path.basename(path))
    # Game pictures of 320 pixels are enlarged many times: keep their pixels sharp.
    small = ' class="pixels"' if width < 640 else ""
    return (f'<a href="img/{name}"><img{small} src="img/{name}" alt="{esc(alt)}" width="{width}" height="{height}"'
            f'{" loading=" + chr(34) + "lazy" + chr(34) if lazy else ""}></a>')


def links_line(info, repo):
    releases = f"{repo_url(repo)}/releases"
    parts = []
    if info:
        when = local_date(info["published"])
        parts.append(ui("version_released", version=info["version"], date=when) if when
                     else ui("version", version=info["version"]))
    parts.append(f'<a href="{esc(releases)}">{ui("all_releases")}</a>')
    parts.append(f'<a href="{esc(PSX_PLACE)}">{ui("psx_place")}</a>')
    return '<p class="links">' + " · ".join(parts) + "</p>"


def download_block(info, repo):
    releases = f"{repo_url(repo)}/releases"
    needs = f'<p class="needs">{esc(_t["needs"])}</p>'
    if info is None:
        return ('<div class="download none">\n'
                f'  <p class="button disabled">{ui("no_release")}</p>\n'
                f'  <p>{ui("first_release_html", releases=releases)}</p>\n'
                f"  {needs}\n  {links_line(info, repo)}\n</div>")
    if not info["packages"]:
        return ('<div class="download">\n'
                f'  <a class="button" href="{esc(info["url"] or releases)}">{ui("download_named", name=info["tag"])}</a>\n'
                f"  {needs}\n  {links_line(info, repo)}\n</div>")
    cards = []
    for kind, *_ in PACKAGES:
        pkg = info["packages"].get(kind)
        if not pkg:
            continue
        words = _t["packages"][kind]
        facts = []
        if pkg["size"]:
            facts.append(f'<dt>{ui("size")}</dt><dd>{esc(pkg["size"])}</dd>')
        if pkg["sha256"]:
            facts.append(f'<dt>SHA-256</dt><dd><code class="sha">{esc(pkg["sha256"])}</code></dd>')
        button = "button" if not cards else "button ghost"
        cards.append(f'<article class="package">\n<h3>{esc(words["title"])}</h3>\n<p>{esc(words["text"])}</p>\n'
                     f'<a class="{button}" href="{esc(pkg["url"])}">{ui("download_named", name=pkg["name"])}</a>\n'
                     f'<dl class="facts">{"".join(facts)}</dl>\n</article>')
    return ('<div class="download">\n<div class="packages">\n' + "\n".join(cards) + "\n</div>\n"
            f"  {needs}\n  {links_line(info, repo)}\n</div>")


def split_lead(notes_html):
    """The notes' first paragraph says what is new: (its text, the rest of the notes)."""
    m = re.match(r"\s*<p\b[^>]*>(.*?)</p>", notes_html or "", re.S)
    if not m:
        return "", notes_html or ""
    return m.group(1).strip(), (notes_html or "")[m.end():]


def whats_new_block(info, notes_html, repo, copies=None, english=True):
    if info is None:
        return ""
    lead, rest = split_lead(prepare_fragment(notes_html or "", repo, ids=False, copies=copies))
    rest = rest.strip()
    # The notes are written in English: in another language's page they are marked as English.
    lang = "" if english else ' lang="en"'
    lead = f'<p class="lead"{lang}>{lead}</p>\n' if lead else ""
    if rest:
        rest = (f'<details>\n<summary>{ui("every_change")}</summary>\n'
                f'<div class="markdown-body"{lang}>\n{rest}\n</div>\n</details>\n')
    if not lead and not rest:
        lead = f'<p>{ui("no_notes")}</p>\n'
    more = f'<p class="more"><a href="{esc(info["url"])}">{ui("release_on_github")}</a></p>\n' if info["url"] else ""
    return (f'<section id="whats-new" class="card">\n<h2>{ui("new_in", version=info["version"])}</h2>\n'
            f"{lead}{rest}{more}</section>")


def cta_block(info, repo):
    releases = f"{repo_url(repo)}/releases"
    if info is None:
        target, label = releases, ui("see_releases")
    else:
        full = info["packages"].get("full") or next(iter(info["packages"].values()), None)
        target = (full or {}).get("url") or info["url"] or releases
        label = ui("download_named", name=info["version"])
    if VIDEO_ID:
        second = f'<a class="button ghost" href="#video">{ui("watch_video")}</a>'
    else:
        second = f'<a class="button ghost" href="#features">{ui("see_features")}</a>'
    return ('<p class="cta">'
            f'<a class="button" href="{esc(target)}">{label}</a>'
            f'{second}</p>\n'
            f'<p class="fine">{ui("free")} {esc(_t["needs"])}</p>')


def hero_shot_block(url):
    """The right half of the top of the page: the video, or the screenshot when there is no video."""
    if VIDEO_ID:
        return f'<div class="hero-shot" id="video">\n{video_block(url)}\n</div>'
    return '<div class="hero-shot">' + image(HERO_SHOT[0], _t["hero_alt"], lazy=False) + "</div>"


def badge_block(info):
    if info is None:
        return ""
    return f'<a class="badge" href="#whats-new"><span>{ui("new")}</span> {ui("version", version=info["version"])}</a>'


def features_block():
    rows = []
    for (path, *_), words in zip(HIGHLIGHTS, _t["highlights"]):
        rows.append('<article class="feature">\n' + image(path, words["alt"]) +
                    f'\n<div>\n<h3>{esc(words["title"])}</h3>\n<p>{esc(words["text"])}</p>\n</div>\n</article>')
    more = "\n".join(f'<li><strong>{esc(m["title"])}</strong> {esc(m["text"])}</li>' for m in _t["more"])
    return (f'<section id="features">\n<h2>{ui("what_you_get")}</h2>\n'
            f'<p class="lead">{esc(_t["features_lead"])}</p>\n' + "\n".join(rows) +
            f'\n<h3 class="more-title">{ui("and_more")}</h3>\n<ul class="more-list">\n{more}\n</ul>\n</section>')


def json_ld(data):
    data = {k: v for k, v in data.items() if v}
    return json.dumps(data, ensure_ascii=False, indent=2).replace("<", "\\u003c")


def app_schema(description, url, info, release, repo, hreflang="en", page_url=None):
    """The app itself, for search engines and AI assistants: what it is, its version and where to get it."""
    info = info or {"version": "", "packages": {}}
    full = info["packages"].get("full") or next(iter(info["packages"].values()), None)
    return json_ld({
        "@context": "https://schema.org",
        "@type": "SoftwareApplication",
        "name": TITLE,
        "description": description,
        "inLanguage": hreflang,
        "url": page_url or url,
        "image": url + "img/" + os.path.basename(HERO_SHOT[0]),
        "applicationCategory": APP_CATEGORY,
        "operatingSystem": APP_SYSTEM,
        "softwareVersion": info["version"],
        "datePublished": str((release or {}).get("published_at") or ""),
        "downloadUrl": (full or {}).get("url", ""),
        "license": APP_LICENSE,
        "isAccessibleForFree": True,
        "offers": {"@type": "Offer", "price": "0", "priceCurrency": "USD"},
        "sameAs": [repo_url(repo), PSX_PLACE],
    })


def video_schema(poster_url, embed_url):
    return json_ld({
        "@context": "https://schema.org",
        "@type": "VideoObject",
        "name": VIDEO_TITLE,
        "description": VIDEO_DESCRIPTION,
        "thumbnailUrl": poster_url,
        "uploadDate": VIDEO_UPLOADED,
        "duration": VIDEO_DURATION,
        "embedUrl": embed_url,
    })


def video_block(url):
    poster = f"img/{os.path.basename(VIDEO_POSTER)}"
    watch_url = f"https://youtu.be/{VIDEO_ID}"
    embed_url = f"https://www.youtube-nocookie.com/embed/{VIDEO_ID}"
    play, link = _t["video_play_label"], _t["video_link_label"]
    return (f'<a class="video" href="{esc(watch_url)}" data-embed="{esc(embed_url)}" '
            f'data-title="{esc(VIDEO_TITLE or play)}">'
            f'<img src="{esc(poster)}" alt="{esc(play)}" width="1280" height="720">'
            '<span class="play" aria-hidden="true"></span></a>\n'
            f'<p class="more"><a href="{esc(watch_url)}">{esc(link)}</a></p>\n'
            f'<script type="application/ld+json">\n{video_schema(url + poster, embed_url)}\n</script>\n'
            '<script src="video.js" defer></script>')


def screenshots_block():
    items = [f"<figure>{image(path, caption)}<figcaption>{esc(caption)}</figcaption></figure>"
             for (path, _), caption in zip(SCREENSHOTS, _t["screenshots"])]
    return (f'<section id="screenshots">\n<h2>{ui("screenshots")}</h2>\n<div class="shots">\n' + "\n".join(items)
            + "\n</div>\n</section>")


def readme_block(readme_html, repo, copies, translated=None):
    """The README's SECTIONS: as GitHub rendered them, or a language's own copy of them (load_sections)."""
    if translated is not None:
        return "\n".join(f'<section class="readme">\n{prepare_fragment(section, repo, ids=False, copies=copies)}\n</section>'
                         for section in translated)
    return "\n".join(f'<section class="readme">\n{prepare_fragment(section, repo, ids=False, copies=copies)}\n</section>'
                     for section in english_sections(readme_html))


def english_sections(readme_html):
    """What a language translates: each of SECTIONS without LEFT_OUT, its headings named as on the page."""
    return [strip_section(heading_ids(section), LEFT_OUT) for section in readme_sections(readme_html).values()]


def language_links(folder):
    """A link to the page in each language. Addresses are written from the root of the site."""
    links = []
    for other, hreflang, name in LANGUAGES:
        current = ' aria-current="true"' if other == folder else ""
        href = "./" if other == "en" else other + "/"
        links.append(f'<a href="{esc(href)}" lang="{esc(hreflang)}" hreflang="{esc(hreflang)}"{current}>{esc(name)}</a>')
    return "\n".join(links)


def languages_block(folder):
    """The list of the page's languages, in the footer: plain links, which a search engine follows."""
    return f'<nav class="langs" id="languages" aria-label="{ui("languages")}">\n{language_links(folder)}\n</nav>'


GLOBE = ('<svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true" fill="none" stroke="currentColor" '
         'stroke-width="1.7" stroke-linecap="round"><circle cx="12" cy="12" r="9.5"/><path d="M2.5 12h19M12 2.5c2.8 2.6 '
         '4.2 5.8 4.2 9.5s-1.4 6.9-4.2 9.5c-2.8-2.6-4.2-5.8-4.2-9.5s1.4-6.9 4.2-9.5Z"/></svg>')


def language_menu(folder):
    """The language menu at the top of the page: the language in use, and the others under it.
    It opens and closes without a script (details); lang.js closes it on a click beside it."""
    name = next(name for other, _, name in LANGUAGES if other == folder)
    return (f'<div class="topbar">\n<details class="lang-menu">\n'
            f'<summary aria-label="{ui("languages")}: {esc(name)}">{GLOBE}<span>{esc(name)}</span></summary>\n'
            f'<nav aria-label="{ui("languages")}">\n{language_links(folder)}\n</nav>\n</details>\n</div>')


def alternates_block(url):
    links = [f'<link rel="alternate" hreflang="{esc(hreflang)}" href="{esc(url + ("" if folder == "en" else folder + "/"))}">'
             for folder, hreflang, _ in LANGUAGES]
    links.append(f'<link rel="alternate" hreflang="x-default" href="{esc(url)}">')
    return "\n".join(links)


def build(readme_md, readme_html, release, notes_html, out_dir, repo=REPO):
    """Writes the page in every language into out_dir and returns the English one."""
    global _t
    description = readme_description(readme_md)
    if not description:
        raise Error("README has no description")
    copies = set(copied())
    info = release_info(release) if release else None
    url = site_url(repo)
    english = english_texts(description)
    source = readme_source(readme_md)

    with open(os.path.join(TEMPLATE_DIR, "index.html"), encoding="utf-8") as f:
        template = string.Template(f.read())
    pages, stale = {}, []
    for folder, hreflang, _ in LANGUAGES:
        is_english = folder == "en"
        translated = None
        if is_english:
            _t = english
        else:
            _t = load_texts(folder, english)
            translated = load_sections(folder, source)
            if translated is None:  # the README moved on: English is right, an old translation may not be
                stale.append(folder)
        page_url = url if is_english else f"{url}{folder}/"
        if translated is not None:
            translated = [current_downloads(section, info) for section in translated]
        body = readme_block(readme_html, repo, copies, translated)
        if not is_english and translated is None:
            body = body.replace('<section class="readme">', '<section class="readme" lang="en">')
        page = template.substitute(
            lang=esc(hreflang),
            title=esc(TITLE),
            page_title=esc(_t["page_title"]),
            description=esc(_t["description"]),
            site_url=esc(page_url),
            alternates=alternates_block(url),
            og_image=esc(url + "img/" + os.path.basename(HERO_SHOT[0])),
            app_schema=app_schema(_t["description"], url, info, release, repo, hreflang, page_url),
            badge=badge_block(info),
            cta=cta_block(info, repo),
            hero_shot=hero_shot_block(url),
            features=features_block(),
            download_title=ui("download"),
            download=download_block(info, repo),
            whats_new=whats_new_block(info, notes_html, repo, copies, english=is_english),
            screenshots=screenshots_block(),
            readme=body,
            footer_license=ui("footer_license_html", license=f"{repo_url(repo)}/blob/{BRANCH}/LICENSE",
                              repo=repo_url(repo), credits=f"{repo_url(repo)}/blob/{BRANCH}/docs/credits.md"),
            footer_legal=ui("footer_legal"),
            languages=languages_block(folder),
            language_menu=language_menu(folder),
        )
        pages[folder] = page if is_english else in_folder(page)
    _t = english
    if stale:
        print(f"site.py: the README's sections changed since they were translated, so these languages show them "
              f"in English: {' '.join(stale)} (docs/releasing.md, The landing page)", file=sys.stderr)

    names = {}
    for path in sorted(copies):
        other = names.setdefault(os.path.basename(path), path)
        if other != path:
            raise Error(f"two images would both be img/{os.path.basename(path)}: {other} and {path}")
    # Only the page's own files are replaced: the folder may hold the menu's downloads.
    img = os.path.join(out_dir, "img")
    if os.path.isdir(img):
        shutil.rmtree(img)
    os.makedirs(img)
    for path in copies:
        shutil.copyfile(os.path.join(ROOT, path), os.path.join(img, os.path.basename(path)))
    for name in STATIC:
        shutil.copyfile(os.path.join(TEMPLATE_DIR, name), os.path.join(out_dir, name))
    with open(os.path.join(out_dir, "sitemap.xml"), "w", encoding="utf-8") as f:
        f.write(sitemap(url, release))
    for folder, page in pages.items():
        where = out_dir if folder == "en" else os.path.join(out_dir, folder)
        os.makedirs(where, exist_ok=True)
        with open(os.path.join(where, "index.html"), "w", encoding="utf-8") as f:
            f.write(page)
    return pages["en"]


def check_languages(readme_md):
    """Says, for each language, whether its texts are complete and its README sections up to date."""
    english, source, failed = english_texts(readme_description(readme_md)), readme_source(readme_md), False
    for folder, _, name in LANGUAGES[1:]:
        try:
            load_texts(folder, english)
            current = load_sections(folder, source) is not None
            print(f"{folder}: OK" if current else
                  f"{folder}: texts OK; the README's sections changed since they were translated (source {source})")
            failed = failed or not current
        except Error as e:
            print(f"{folder}: {e}")
            failed = True
    return 1 if failed else 0


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def main(argv=None):
    p = argparse.ArgumentParser(description="Build the landing page into build/site/.")
    p.add_argument("--readme", default=os.path.join(ROOT, "README.md"), help="README.md (Markdown)")
    p.add_argument("--readme-html", default=os.path.join(TESTDATA, "readme.html"), help="README.md rendered by GitHub")
    p.add_argument("--release", default=os.path.join(TESTDATA, "release.json"),
                   help="GET /repos/{repo}/releases/latest; {} or missing: no release yet")
    p.add_argument("--notes-html", default=None, help="the release notes rendered by GitHub")
    p.add_argument("--out", default=os.path.join(ROOT, "build", "site"))
    p.add_argument("--repo", default=REPO)
    p.add_argument("--check", action="store_true",
                   help="only check the languages in site/i18n against the English texts and the README")
    args = p.parse_args(argv)
    if args.check:
        return check_languages(read(args.readme))
    notes = args.notes_html
    if notes is None and args.release == p.get_default("release"):
        notes = os.path.join(TESTDATA, "notes.html")
    try:
        release = load_release(args.release)
        build(read(args.readme), read(args.readme_html), release, read(notes) if notes and release else "",
              args.out, args.repo)
    except (Error, OSError, ValueError) as e:
        print(f"site.py: {e}", file=sys.stderr)
        return 1
    print(f"site.py: wrote {os.path.relpath(args.out)}"
          f" ({'release ' + release['tag_name'] if release else 'no release yet'})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
