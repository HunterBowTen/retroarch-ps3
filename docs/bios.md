# BIOS and system files

A BIOS is firmware for the machine you’re emulating. Start with your own
game and the files needed for its specific system. You can test the installation
with **Mr.Boom → Start Core** without adding firmware.

There are two ways to add a BIOS: [download it from the menu](#download-missing-files-from-the-menu)
with the PS3 online, or [copy your own file](#copy-your-own-file) to the console.

## Download missing files from the menu

**Main Menu → Online Updater → Core System Files Downloader** lists the BIOS
files that the packaged cores name and your `system` folder lacks. Select one
file, or **Download All Missing Files** (90 files, 22 MB, one after another).
Each file goes to its place below `system/`, and leaves the list once it's there.

The files come from the [RetroBIOS](https://github.com/Abdess/retrobios)
collection. They belong to the consoles' makers, and RetroBIOS doesn't license
them: download a BIOS only for a machine you own. A download that fails means
the file is gone from that collection, so copy your own file as described below.
`nes.pal` isn't in the collection.

Download the files before you play a system. A save state remembers the BIOS it
was made with: on a PS3, a Game Boy Advance state made without `gba_bios.bin`
loaded with a "different version of the BIOS" warning once the file was there,
and the game then ran wrong. Start such a game again without the old state.

## Copy your own file

1. Close RetroRSX. Use a PS3 file manager or FTP to open
   `/dev_hdd0/game/RRSX00001/USRDIR/system/`. Create `system` if missing.
2. Copy your own firmware there. Match capitalization and keep subfolders.
   For example, `scph5501.bin` becomes
   `/dev_hdd0/game/RRSX00001/USRDIR/system/scph5501.bin`.
3. Launch the core and reopen the game. Check **Settings → Directory → System/BIOS**
   if you use a custom location. The missing-firmware prompt is disabled by
   default. A core may report missing files itself.

## Common cases

| System | Start here |
| --- | --- |
| PlayStation | PCSX ReARMed lists optional `scph5500.bin` (Japan), `scph5501.bin` (US) and `scph5502.bin` (Europe). Match the disc region. |
| Dreamcast | NotDC needs your own `dc/dc_boot.bin`; `dc/dc_flash.bin` is optional. The menu's downloader doesn't offer them. See [Dreamcast](playing-games.md#dreamcast). |
| Sega CD | Genesis Plus GX needs the file for the game's region: `bios_CD_U.bin` (US), `bios_CD_E.bin` (Europe) or `bios_CD_J.bin` (Japan). |
| ColecoVision | blueMSX needs `Machines/COL - ColecoVision/coleco.rom`. Without it, a blue MSX screen says "No cartridge found". |
| Game Boy Advance | gpSP needs `gba_bios.bin`; mGBA runs without it. Add it before you make save states. |
| Arcade | See [parent and BIOS archives](usb-drives.md#arcade). For OutRun use [Cannonball game data](usb-drives.md#bios-and-game-data). |
| PC Engine | For Super CD-ROM², check `syscard3.pce`. A cartridge test doesn’t verify CD games. |
| MSX | Try blueMSX first. The full build and its core ZIP supply C-BIOS and the database. A “No cartridge found” screen means you can now load a game. |
| Famicom Disk System | Nestopia and FCEUmm list `disksys.rom` for disk games. Ordinary NES cartridges are a separate case. |
| Atari Lynx | Handy lists `lynxboot.img` as optional. |
| Intellivision | FreeIntv needs **both** `exec.bin` and `grom.bin`. Without them, a game stops at an error screen. |

## All packaged cores

Search by menu name or the core ID from your ZIP. Each path is relative to
`system/`. The table reproduces the **core author's metadata** in this build.

- **Required** means the info file marks the entry mandatory. Some rows cover
  several machine models. Pick the files for the model you’re using.
- **Optional** can still mean essential for a particular mode. The bk monitor
  and TI-83 ROMs below stopped the hardware test when missing.
- **Unspecified** means a path was supplied without a requirement flag.
  A dash means no entry in that column. Games and engine data are separate.
- Rebuild the table after a full build with `python3 scripts/check-docs.py --write-bios`.

<!-- generated from staged core info -->

| Core ID | Menu name | Required | Optional | Unspecified |
| --- | --- | --- | --- | --- |
| `atari800` | Atari - 400/800/600XL/800XL/130XE/5200 (Atari800) | — | `5200.rom`<br>`ATARIBAS.ROM`<br>`ATARIOSA.ROM`<br>`ATARIOSB.ROM`<br>`ATARIXL.ROM`<br>`BB01R4_OS.ROM`<br>`XEGAME.ROM` | — |
| `bluemsx` | MSX/SVI/ColecoVision/SG-1000 (blueMSX) | `Databases/msxromdb.xml` | `Machines/Shared Roms/MSX.rom`<br>`Machines/COL - ColecoVision/coleco.rom` | — |
| `cannonball` | Cannonball | — | — | — |
| `cap32` | Amstrad - CPC/GX4000 (Caprice32) | — | — | — |
| `dosbox_svn` | DOS (DOSBox-SVN) | — | — | — |
| `ecwolf` | Wolfenstein 3D (ECWolf) | — | — | `ecwolf.pk3` |
| `fbalpha2012` | Arcade (FB Alpha 2012) | — | — | — |
| `fbalpha2012_cps2` | Arcade (FB Alpha 2012 CPS-2) | — | — | — |
| `fbalpha2012_neogeo` | Arcade (FB Alpha 2012 Neo Geo) | — | — | — |
| `fbneo_cps12` | Arcade (FinalBurn Neo) (CPS-1 / CPS-2) | — | `fbneo/hiscore.dat` | — |
| `fbneo_neogeo` | Arcade (FinalBurn Neo) (Neo-Geo) | — | `fbneo/neogeo.zip`<br>`fbneo/neocdz.zip`<br>`fbneo/hiscore.dat` | — |
| `fceumm` | Nintendo - NES / Famicom (FCEUmm) | — | `disksys.rom`<br>`nes.pal`<br>`gamegenie.nes` | — |
| `freeintv` | Mattel - Intellivision (FreeIntv) | `exec.bin`<br>`grom.bin` | — | — |
| `fuse` | Sinclair - ZX Spectrum (Fuse) | — | `fuse/128p-0.rom`<br>`fuse/128p-1.rom`<br>`fuse/trdos.rom`<br>`fuse/gluck.rom`<br>`fuse/256s-0.rom`<br>`fuse/256s-1.rom`<br>`fuse/256s-2.rom`<br>`fuse/256s-3.rom` | — |
| `gambatte` | Nintendo - Game Boy / Color (Gambatte) | — | `gb_bios.bin`<br>`gbc_bios.bin` | — |
| `gearboy` | Nintendo - Game Boy / Color / Super Game Boy (Gearboy) | — | `dmg_boot.bin`<br>`cgb_boot.bin`<br>`SGB1.sfc`<br>`SGB2.sfc` | — |
| `genesis_plus_gx` | Sega - MS/GG/MD/CD (Genesis Plus GX) | — | `bios_MD.bin`<br>`bios_CD_E.bin`<br>`bios_CD_U.bin`<br>`bios_CD_J.bin`<br>`bios_E.sms`<br>`bios_U.sms`<br>`bios_J.sms`<br>`bios.gg`<br>`sk.bin`<br>`sk2chip.bin`<br>`areplay.bin`<br>`ggenie.bin` | — |
| `gpsp` | Nintendo - Game Boy Advance (gpSP) | `gba_bios.bin` | — | — |
| `gw` | Handheld Electronic (GW) | — | — | — |
| `handy` | Atari - Lynx (Handy) | — | `lynxboot.img` | — |
| `mame2003_midway` | Arcade (MAME 2003 Midway) | — | — | — |
| `mame2003_plus` | Arcade (MAME 2003-Plus) | — | — | — |
| `mednafen_ngp` | SNK - Neo Geo Pocket / Color (Beetle NeoPop) | — | — | — |
| `mednafen_pce_fast` | NEC - PC Engine / CD (Beetle PCE FAST) | — | `syscard3.pce`<br>`syscard2.pce`<br>`syscard1.pce`<br>`gexpress.pce` | — |
| `mednafen_supergrafx` | NEC - PC Engine SuperGrafx (Beetle SuperGrafx) | — | `syscard3.pce`<br>`syscard2.pce`<br>`syscard1.pce`<br>`gexpress.pce` | — |
| `mednafen_vb` | Nintendo - Virtual Boy (Beetle VB) | — | — | — |
| `mednafen_wswan` | Bandai - WonderSwan/Color (Beetle Wonderswan) | — | — | — |
| `mgba` | Nintendo - Game Boy Advance (mGBA) | — | `gba_bios.bin`<br>`gb_bios.bin`<br>`gbc_bios.bin`<br>`sgb_bios.bin` | — |
| `mrboom` | Mr.Boom (Bomberman) | — | — | — |
| `neocd` | SNK - Neo Geo CD (NeoCD) | — | `neocd/neocd_f.rom`<br>`neocd/neocd_sf.rom`<br>`neocd/front-sp1.bin`<br>`neocd/neocd_t.rom`<br>`neocd/neocd_st.rom`<br>`neocd/top-sp1.bin`<br>`neocd/neocd_z.rom`<br>`neocd/neocd_sz.rom`<br>`neocd/neocd.bin`<br>`neocd/ng-lo.rom`<br>`neocd/000-lo.lo`<br>`neocd/uni-bioscd.rom` | — |
| `nestopia` | Nintendo - NES / Famicom (Nestopia) | — | `disksys.rom` | — |
| `notdc` | Sega - Dreamcast (NotDC) | `dc/dc_boot.bin` | `dc/dc_flash.bin` | — |
| `nxengine` | Cave Story (NXEngine) | — | — | — |
| `pcsx_rearmed` | Sony - PlayStation (PCSX ReARMed) | — | `scph5500.bin`<br>`scph5501.bin`<br>`scph5502.bin`<br>`psxonpsp660.bin` | — |
| `picodrive` | Sega - MS/GG/MD/CD/32X (PicoDrive) | — | `bios_CD_E.bin`<br>`bios_CD_U.bin`<br>`bios_CD_J.bin` | — |
| `pokemini` | Nintendo - Pokemon Mini (PokeMini) | — | `bios.min` | — |
| `prboom` | Doom (PrBoom) | — | — | — |
| `prosystem` | Atari - 7800 (ProSystem) | — | `7800 BIOS (U).rom` | — |
| `puae` | Commodore - Amiga (PUAE) | `kick34005.A500`<br>`kick40068.A1200`<br>`kick40060.CD32`<br>`kick40060.CD32.ext` | `kick33180.A500`<br>`kick37175.A500`<br>`kick37350.A600`<br>`kick40063.A600`<br>`kick39106.A1200`<br>`kick39106.A4000`<br>`kick40068.A4000`<br>`kick34005.CDTV` | — |
| `salsa64` | Nintendo - Nintendo 64 (Salsa64) | — | — | — |
| `snes9x` | Nintendo - SNES / SFC (Snes9x) | — | `BS-X.bin`<br>`STBIOS.bin` | — |
| `snes9x2010` | Nintendo - SNES / SFC (Snes9x 2010) | — | — | — |
| `stella2014` | Atari - 2600 (Stella 2014) | — | — | — |
| `tyrquake` | Quake (TyrQuake) | — | — | — |
| `vecx` | GCE - Vectrex (vecx) | — | — | — |
| `vice_x64` | Commodore - C64 (VICE x64, fast) | — | `vice/JiffyDOS_C64.bin`<br>`vice/JiffyDOS_1541-II.bin`<br>`vice/JiffyDOS_1571_repl310654.bin`<br>`vice/JiffyDOS_1581.bin` | — |
| `vitaquake2` | Quake II (vitaQuake 2) | — | — | — |
