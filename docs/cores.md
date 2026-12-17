# Supported systems and cores

The full package includes all of these. The names are the ones in RetroRSX’s
*Load Core* list. Where a system has two cores, the first is the default and the
second is the alternate. Which folder each system’s games go in: [USB drives and folders](usb-drives.md#folder-layout).

RPCS3 result:
- **Runs:** a free test game or program played.
- **Boots:** the system’s own start screen (BASIC, BIOS logo) with no game.
- **Needs BIOS:** the core started and asks for firmware we can’t ship. Put it in
  `/dev_hdd0/game/RRSX00001/USRDIR/system/`.
- **Menu:** the core loads, but no free test game was available to try.

## Consoles and handhelds

| System | Cores | RPCS3 result |
| --- | --- | --- |
| NES / Famicom | Nestopia, FCEUmm | Runs |
| SNES / Super Famicom | Snes9x, Snes9x 2010 | Runs |
| Game Boy / Game Boy Color | Gearboy, Gambatte | Runs |
| Game Boy Advance | mGBA, gpSP | Runs |
| Virtual Boy | Beetle VB | Runs |
| Pokémon Mini | PokeMini | Runs |
| Game & Watch | GW | Menu |
| Mega Drive / Genesis | Genesis Plus GX, PicoDrive | Runs |
| Master System / Game Gear | Genesis Plus GX, Gearsystem | Runs |
| 32X | PicoDrive | Not tested separately |
| PlayStation | PCSX-ReARMed | Runs |
| PC Engine / TurboGrafx-16 | Beetle PCE Fast | Runs |
| SuperGrafx | Beetle SuperGrafx | Runs |
| Neo Geo Pocket / Color | Beetle NeoPop | Runs |
| Neo Geo CD | NeoCD | Needs BIOS |
| WonderSwan / Color | Beetle WonderSwan | Runs |
| Atari 2600 | Stella 2014 | Runs |
| Atari 7800 | ProSystem | Menu |
| Atari Lynx | Handy, Beetle Lynx | Needs BIOS |
| Atari Jaguar | Virtual Jaguar | Boots |
| Intellivision | FreeIntv | Needs BIOS |
| Odyssey² | O2EM | Needs BIOS |
| Vectrex | vecx | Runs |
| Fairchild Channel F | FreeChaF | Needs BIOS |
| Uzebox | uzem | Runs |

## Arcade

| System | Cores | RPCS3 result |
| --- | --- | --- |
| Arcade (MAME 0.78 era) | MAME 2003-Plus, MAME 2003 (0.78) | Runs (MAME 2003-Plus) |
| Midway arcade | MAME 2003 Midway (0.78) | Menu |
| Arcade (FB Alpha) | FB Alpha 2012 | Menu |
| Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | Menu |
| Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | Needs BIOS |
| OutRun | Cannonball | Menu (needs the OutRun ROMs) |

## Computers

| System | Cores | RPCS3 result |
| --- | --- | --- |
| Amiga | PUAE | Boots (built-in AROS) |
| Commodore 64 | VICE x64sc, VICE x64 | Boots |
| Commodore VIC-20 | VICE xvic | Boots |
| Commodore 128 | VICE x128 | Boots |
| Commodore Plus/4 | VICE xplus4 | Boots |
| Commodore PET | VICE xpet | Boots |
| Commodore CBM-II | VICE xcbm2 | Boots |
| ZX Spectrum | Fuse | Boots |
| ZX81 | 81 | Menu |
| Amstrad CPC | Caprice32, CrocoDS | Boots |
| MSX / MSX2 | blueMSX, fMSX | Boots (free C-BIOS) |
| Atari 8-bit | Atari800 | Boots (built-in AltirraOS) |
| DOS | DOSBox-SVN | Runs |
| Thomson TO8 / MO5 | theodore | Boots |
| NEC PC-88 | QUASI88 | Needs BIOS |
| NEC PC-98 | Neko Project II Kai | Needs BIOS |
| Sharp X1 | x1 | Needs BIOS |
| Elektronika BK | bk | Needs BIOS |
| Palm OS | Mu | Needs BIOS |
| TI-83 | Numero | Needs BIOS |

## Game engines

| Game | Core | RPCS3 result |
| --- | --- | --- |
| Doom | PrBoom | Runs |
| Quake | TyrQuake | Runs |
| Quake II | vitaQuake 2 | Runs |
| Wolfenstein 3D | ECWolf | Runs |
| Cave Story | NXEngine | Runs |
| Rick Dangerous | XRick | Runs |
| Mr.Boom | Mr.Boom | Runs (built in) |
| LowRes NX | lowresnx | Runs |

Not included: Nintendo DS, whose core doesn’t build yet. PSP, PS2 and other later
systems are too heavy for RetroArch on the PS3.
