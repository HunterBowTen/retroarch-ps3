# Configure the main features

Short recipes for the features people turn on first. Each ends with a link to the
full description. Everything here is optional: RetroRSX plays games without it.

Open the Quick Menu in a game with **L3 + R3** together. A setting changed there can
be kept for one core or one game with **Quick Menu → Overrides**.

Which of these ran on a real PS3 and which only in the emulator: [features](features.md).

## Picture

**CRT filter** (scanlines or a CRT mask)

1. Start a game and open the Quick Menu.
2. Choose **CRT Filter**: **Off**, **Scanlines** or **CRT**.

It costs no measurable speed. [More](online.md#crt-filter).

**Bezels** (artwork in the black bars)

1. In a game, open **Quick Menu → Bezels**.
2. Turn **Display Overlay** on. Each system shows its own bezel.

The first time, the PS3 needs the internet: the bezels download (3.2 MB, once) and appear
a few seconds after the game starts.

If a black band shows between the game and the bezel, turn **Settings → Video →
Scaling → Integer Scale** off. Bezels may cost speed in heavy cores.
[More](online.md#bezels).

**FPS counter:** **Settings → User Interface → On-Screen Notifications →
Notification Visibility → Display Framerate**. It stays on in every game until you turn
it off. **Display Statistics** in the same list adds frame times.

## Saving

**Resume where you left off** is already on for 17 console and handheld cores:
close a game and it continues there next time. For a fresh start, choose
**Quick Menu → Reset**. To change it for a core, set `savestate_auto_save` and
`savestate_auto_load` in `config/<core>/<core>.cfg`.
[More](online.md#resume-where-you-left-off).

**Rewind**

1. Open **Settings → Frame Throttle → Rewind** and turn **Rewind Support** on.
2. Open **Settings → Input → Hotkeys → Rewind** and pick a controller button.
3. In a game, hold that button.

Use it with 8-bit and 16-bit cores: it costs speed and memory. [More](online.md#rewind).

**Cloud Sync** (saves on your own server)

1. Open **Settings → Saving → Cloud Sync** and turn it on.
2. Set the driver to `webdav`, then enter your server's URL, user name and password.
3. Restart RetroRSX: it syncs at start-up.

[More](online.md#cloud-sync).

## Menu

**Language**

1. Connect the PS3 to the internet.
2. Open **Settings → User Interface → Language** and pick one.

RetroRSX downloads that language once, then switches. [More](online.md#menu-language).

**Look of the menu:** **Settings → Drivers → Menu**, or **Quick Menu → Menu** in a game. It changes
at once.

| Pick | What it is |
| --- | --- |
| `ozone` | The default: icons, box art and a side bar |
| `xmb` | The PS3's own style, and faster |
| `rgui` | Plain text, the lightest |

### RGUI, the plain text menu

- **Colors:** **Settings → User Interface → Appearance → Color Theme**. Brogrammer and the other themes
  are built in. The default is Classic Green.
- **Size:** RGUI fills the game's picture area, so it is 4:3 on a wide TV. For a wide menu, set
  **Aspect Ratio** to **16:9** and **Lock Aspect Ratio** to **Fit Screen** in the same place.
- **Languages:** RGUI has letters for most languages, but not for Arabic, Persian, Hebrew, Thai and some
  others. It shows the menu in English for these; Ozone and XMB show them as before.

### Box art, sounds and wallpaper

**Box art** is on by default and downloads as you browse a list. If the menu feels
slow, set **Settings → User Interface → Appearance → Primary Thumbnail** and
**Secondary Thumbnail** to **OFF**. [More](online.md#box-art).

**Menu sounds:** **Settings → Audio → Menu Sounds**. [More](online.md#menu-sounds).

**Wallpaper:** **Settings → User Interface → Appearance → Background Image**, then
`assets/wallpapers/retrorsx.png`. It halves the menu's frame rate.
[More](online.md#wallpaper).

## Controls

**Change a game's buttons**

1. Open **Quick Menu → Controls → Port 1 Controls** and change a mapping.
2. Under **Manage Remap Files**, choose **Save Game Remap File** to keep it for
   that game only.

[More](playing-games.md#controller-shortcuts).

**Less input lag (Run-Ahead):** **Settings → Latency → Run-Ahead**.
Only for light cores (NES, Game Boy, Master System). [More](online.md#run-ahead).

## Online

**Netplay**

1. Both players need the same RetroRSX version, core and game file.
2. Host: load the game, then **Netplay → Host → Start Netplay Host**.
3. Guest: **Netplay → Connect to Netplay Host** and enter the host's IP address.

[More](online.md#play-together-netplay).

**RetroAchievements**

1. Create an account on retroachievements.org.
2. Open **Settings → Achievements**, turn **Achievements** on, and enter your
   user name and password.
3. On NES, play with FCEUmm: RetroAchievements doesn't support Nestopia, the default.

Hardcore mode is on by default and turns off save states, resume and rewind.
[More, and the core for each system](online.md#retroachievements).

**Cheats**

1. Choose **Online Updater → Update Cheats** (about 15 minutes on a PS3).
2. In a game, choose **Quick Menu → Cheats → Load Cheat File (Replace)**.

[More](online.md#cheats).

## Per-core settings

RetroRSX keeps a settings file per core in
`/dev_hdd0/home/<user>/retrorsx/config/<core>/<core>.cfg`. It's copied there the
first time the core runs and is never replaced, so your changes survive updates.
Edit it only while RetroRSX is closed: RetroRSX rewrites its settings on exit.
