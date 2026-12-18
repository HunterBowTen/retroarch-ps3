# BIOS and system files

A BIOS is firmware for the machine you’re emulating. Start with your own
game and the files needed for its specific system. You can test the installation
with **Mr.Boom → Start Core** without adding firmware.

## Install a file

1. Close RetroRSX. Use a PS3 file manager or FTP to open
   `/dev_hdd0/game/RRSX00001/USRDIR/system/`. Create `system` if missing.
2. Copy your own firmware there. Match capitalization and keep subfolders.
   For example, `bk/MONIT10.ROM` becomes
   `/dev_hdd0/game/RRSX00001/USRDIR/system/bk/MONIT10.ROM`.
3. Launch the core and reopen the game. Check **Settings → Directory → System/BIOS**
   if you use a custom location. The missing-firmware prompt is disabled by
   default. A core may report missing files itself.

## Common cases

| System | Start here |
| --- | --- |
| PlayStation | PCSX ReARMed lists optional `scph5500.bin` (Japan), `scph5501.bin` (US) and `scph5502.bin` (Europe). Match the disc region. |
| Intellivision | FreeIntv needs **both** `exec.bin` and `grom.bin`. Without them, 4-Tris stopped at an error screen. |
| TI-83 | Use the ROM for your calculator. Numero asked for `ti83se.rom`, `ti83plus.rom` or `ti83.rom`. |
| MSX | Try blueMSX first. The full build and its core ZIP supply C-BIOS and the database. A “No cartridge found” screen means you can now load a game. |
| Atari Lynx | Both cores list `lynxboot.img`. Handy marks it optional and Beetle Lynx marks it required. |
| PC Engine | For Super CD-ROM², check `syscard3.pce`. A cartridge test doesn’t verify CD games. |
| Famicom Disk System | Nestopia and FCEUmm list `disksys.rom` for disk games. Ordinary NES cartridges are a separate case. |
| Arcade | See [parent and BIOS archives](usb-drives.md#arcade). For OutRun use [Cannonball game data](usb-drives.md#bios-and-game-data). |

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
| `81` | Sinclair - ZX 81 (EightyOne) | — | — | — |
| `atari800` | Atari - 400/800/600XL/800XL/130XE/5200 (Atari800) | — | `5200.rom`<br>`ATARIBAS.ROM`<br>`ATARIOSA.ROM`<br>`ATARIOSB.ROM`<br>`ATARIXL.ROM`<br>`BB01R4_OS.ROM`<br>`XEGAME.ROM` | — |
| `bk` | Elektronika - BK-0010/BK-0011(M) | — | `bk/B11M_BOS.ROM`<br>`bk/B11M_EXT.ROM`<br>`bk/BAS11M_0.ROM`<br>`bk/BAS11M_1.ROM`<br>`bk/DISK_327.ROM`<br>`bk/BASIC10.ROM`<br>`bk/FOCAL10.ROM`<br>`bk/MONIT10.ROM` | — |
| `bluemsx` | MSX/SVI/ColecoVision/SG-1000 (blueMSX) | `Databases/msxromdb.xml` | `Machines/Shared Roms/MSX.rom` | — |
| `cannonball` | Cannonball | — | — | — |
| `cap32` | Amstrad - CPC/GX4000 (Caprice32) | — | — | — |
| `crocods` | Amstrad - CPC (CrocoDS) | — | — | — |
| `dosbox_svn` | DOS (DOSBox-SVN) | — | — | — |
| `ecwolf` | Wolfenstein 3D (ECWolf) | — | — | `ecwolf.pk3` |
| `fbalpha2012` | Arcade (FB Alpha 2012) | — | — | — |
| `fbalpha2012_cps2` | Arcade (FB Alpha 2012 CPS-2) | — | — | — |
| `fbalpha2012_neogeo` | Arcade (FB Alpha 2012 Neo Geo) | — | — | — |
| `fbneo_cps12` | Arcade (FinalBurn Neo) (CPS-1 / CPS-2) | — | `fbneo/hiscore.dat` | — |
| `fbneo_neogeo` | Arcade (FinalBurn Neo) (Neo-Geo) | — | `fbneo/neogeo.zip`<br>`fbneo/neocdz.zip`<br>`fbneo/hiscore.dat` | — |
| `fceumm` | Nintendo - NES / Famicom (FCEUmm) | — | `disksys.rom`<br>`nes.pal`<br>`gamegenie.nes` | — |
| `fmsx` | Microsoft - MSX (fMSX) | `MSX.ROM`<br>`MSX2.ROM`<br>`MSX2EXT.ROM`<br>`MSX2P.ROM`<br>`MSX2PEXT.ROM` | `DISK.ROM`<br>`FMPAC.ROM`<br>`MSXDOS2.ROM`<br>`PAINTER.ROM`<br>`KANJI.ROM` | — |
| `freechaf` | Fairchild - ChannelF (FreeChaF) | `sl31253.bin`<br>`sl31254.bin`<br>`sl90025.bin` | — | — |
| `freeintv` | Mattel - Intellivision (FreeIntv) | `exec.bin`<br>`grom.bin` | — | — |
| `fuse` | Sinclair - ZX Spectrum (Fuse) | — | `fuse/128p-0.rom`<br>`fuse/128p-1.rom`<br>`fuse/trdos.rom`<br>`fuse/gluck.rom`<br>`fuse/256s-0.rom`<br>`fuse/256s-1.rom`<br>`fuse/256s-2.rom`<br>`fuse/256s-3.rom` | — |
| `gambatte` | Nintendo - Game Boy / Color (Gambatte) | — | `gb_bios.bin`<br>`gbc_bios.bin` | — |
| `gearboy` | Nintendo - Game Boy / Color / Super Game Boy (Gearboy) | — | `dmg_boot.bin`<br>`cgb_boot.bin`<br>`SGB1.sfc`<br>`SGB2.sfc` | — |
| `gearsystem` | Sega - MS/GG/SG-1000 (Gearsystem) | — | `bios.sms`<br>`bios.gg` | — |
| `genesis_plus_gx` | Sega - MS/GG/MD/CD (Genesis Plus GX) | — | `bios_MD.bin`<br>`bios_CD_E.bin`<br>`bios_CD_U.bin`<br>`bios_CD_J.bin`<br>`bios_E.sms`<br>`bios_U.sms`<br>`bios_J.sms`<br>`bios.gg`<br>`sk.bin`<br>`sk2chip.bin`<br>`areplay.bin`<br>`ggenie.bin` | — |
| `gpsp` | Nintendo - Game Boy Advance (gpSP) | `gba_bios.bin` | — | — |
| `gw` | Handheld Electronic (GW) | — | — | — |
| `handy` | Atari - Lynx (Handy) | — | `lynxboot.img` | — |
| `lowresnx` | LowRes NX | — | — | — |
| `mame2003` | Arcade (MAME 2003) | — | — | — |
| `mame2003_midway` | Arcade (MAME 2003 Midway) | — | — | — |
| `mame2003_plus` | Arcade (MAME 2003-Plus) | — | — | — |
| `mednafen_lynx` | Atari - Lynx (Beetle Lynx) | `lynxboot.img` | — | — |
| `mednafen_ngp` | SNK - Neo Geo Pocket / Color (Beetle NeoPop) | — | — | — |
| `mednafen_pce_fast` | NEC - PC Engine / CD (Beetle PCE FAST) | — | `syscard3.pce`<br>`syscard2.pce`<br>`syscard1.pce`<br>`gexpress.pce` | — |
| `mednafen_supergrafx` | NEC - PC Engine SuperGrafx (Beetle SuperGrafx) | — | `syscard3.pce`<br>`syscard2.pce`<br>`syscard1.pce`<br>`gexpress.pce` | — |
| `mednafen_vb` | Nintendo - Virtual Boy (Beetle VB) | — | — | — |
| `mednafen_wswan` | Bandai - WonderSwan/Color (Beetle Wonderswan) | — | — | — |
| `mgba` | Nintendo - Game Boy Advance (mGBA) | — | `gba_bios.bin`<br>`gb_bios.bin`<br>`gbc_bios.bin`<br>`sgb_bios.bin` | — |
| `mrboom` | Mr.Boom (Bomberman) | — | — | — |
| `mu` | Palm OS (Mu) | `palmos41-en-m515.rom` | `palmos40-en-m500.rom`<br>`palmos52-en-t3.rom`<br>`palmos60-en-t3.rom`<br>`bootloader-dbvz.rom` | — |
| `neocd` | SNK - Neo Geo CD (NeoCD) | — | `neocd/neocd_f.rom`<br>`neocd/neocd_sf.rom`<br>`neocd/front-sp1.bin`<br>`neocd/neocd_t.rom`<br>`neocd/neocd_st.rom`<br>`neocd/top-sp1.bin`<br>`neocd/neocd_z.rom`<br>`neocd/neocd_sz.rom`<br>`neocd/neocd.bin`<br>`neocd/ng-lo.rom`<br>`neocd/000-lo.lo`<br>`neocd/uni-bioscd.rom` | — |
| `nestopia` | Nintendo - NES / Famicom (Nestopia) | — | `disksys.rom` | — |
| `np2kai` | NEC - PC-98 (Neko Project II Kai) | — | `np2kai/font.bmp`<br>`np2kai/FONT.ROM`<br>`np2kai/bios.rom`<br>`np2kai/itf.rom`<br>`np2kai/sound.rom`<br>`np2kai/2608_BD.WAV`<br>`np2kai/2608_SD.WAV`<br>`np2kai/2608_TOP.WAV`<br>`np2kai/2608_HH.WAV`<br>`np2kai/2608_TOM.WAV`<br>`np2kai/2608_RIM.WAV` | — |
| `numero` | Texas Instruments TI-83 (Numero) | — | `ti83se.rom`<br>`ti83plus.rom`<br>`ti83.rom` | — |
| `nxengine` | Cave Story (NXEngine) | — | — | — |
| `o2em` | Magnavox - Odyssey2 / Philips Videopac+ (O2EM) | `o2rom.bin`<br>`c52.bin`<br>`g7400.bin`<br>`jopac.bin` | — | — |
| `pcsx_rearmed` | Sony - PlayStation (PCSX ReARMed) | — | `scph5500.bin`<br>`scph5501.bin`<br>`scph5502.bin`<br>`psxonpsp660.bin` | — |
| `picodrive` | Sega - MS/GG/MD/CD/32X (PicoDrive) | — | `bios_CD_E.bin`<br>`bios_CD_U.bin`<br>`bios_CD_J.bin` | — |
| `pokemini` | Nintendo - Pokemon Mini (PokeMini) | — | `bios.min` | — |
| `prboom` | Doom (PrBoom) | — | — | — |
| `prosystem` | Atari - 7800 (ProSystem) | — | `7800 BIOS (U).rom` | — |
| `puae` | Commodore - Amiga (PUAE) | `kick34005.A500`<br>`kick40068.A1200`<br>`kick40060.CD32`<br>`kick40060.CD32.ext` | `kick33180.A500`<br>`kick37175.A500`<br>`kick37350.A600`<br>`kick40063.A600`<br>`kick39106.A1200`<br>`kick39106.A4000`<br>`kick40068.A4000`<br>`kick34005.CDTV` | — |
| `quasi88` | NEC - PC-88 series (QUASI88) | `quasi88/n88.rom`<br>`quasi88/n88_0.rom` | `quasi88/n88_1.rom`<br>`quasi88/n88_2.rom`<br>`quasi88/n88_3.rom`<br>`quasi88/n88n.rom`<br>`quasi88/disk.rom`<br>`quasi88/n88knj1.rom`<br>`quasi88/n88knj2.rom`<br>`quasi88/n88jisho.rom` | — |
| `snes9x` | Nintendo - SNES / SFC (Snes9x) | — | `BS-X.bin`<br>`STBIOS.bin` | — |
| `snes9x2010` | Nintendo - SNES / SFC (Snes9x 2010) | — | — | — |
| `stella2014` | Atari - 2600 (Stella 2014) | — | — | — |
| `theodore` | Thomson - MO/TO (Theodore) | — | — | — |
| `tyrquake` | Quake (TyrQuake) | — | — | — |
| `vecx` | GCE - Vectrex (vecx) | — | — | — |
| `vice_x64` | Commodore - C64 (VICE x64, fast) | — | `vice/JiffyDOS_C64.bin`<br>`vice/JiffyDOS_1541-II.bin`<br>`vice/JiffyDOS_1571_repl310654.bin`<br>`vice/JiffyDOS_1581.bin` | — |
| `vice_xcbm2` | Commodore - CBM-II 6x0/7x0 (VICE xcbm2) | — | — | — |
| `vice_xpet` | Commodore - PET (VICE xpet) | — | — | — |
| `vice_xplus4` | Commodore - PLUS/4 (VICE xplus4) | — | — | — |
| `vice_xvic` | Commodore - VIC-20 (VICE xvic) | — | — | — |
| `vitaquake2` | Quake II (vitaQuake 2) | — | — | — |
| `x1` | Sharp X1 (X Millennium) | — | `xmil/IPLROM.X1`<br>`xmil/IPLROM.X1T` | — |
| `xrick` | Rick Dangerous (XRick) | — | — | — |
