/* RetroRSX: the external emulators, and how each is told which game to open
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * To add one: a row in the table below, info/external_<id>_libretro.info, and
 * its game list in scripts/playlists.py. See docs/internal/external-emulators.md. */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "emulators.h"

const char *emulators_root = "";

static bool title_path(const struct emulator *emu, const char *file,
      char *s, size_t len)
{
   int n = snprintf(s, len, "%s/dev_hdd0/game/%s/%s",
         emulators_root, emu->title_id, file);
   return n > 0 && (size_t)n < len;
}

static bool write_line(const char *path, const char *line)
{
   FILE *f = fopen(path, "wb");
   bool ok;
   if (!f)
      return false;
   ok = fprintf(f, "%s\n", line) > 0;
   return fclose(f) == 0 && ok;
}

/* PlayCube 1.0 ignores its arguments. It selects the game that this file
 * names, the last one played, when its own search found that very path; it
 * looks in "roms/gamecube", and the PS3's FAT32 drives take any case. */
static bool choose_playcube(const struct emulator *emu, const char *game)
{
   char path[512];
   char line[256]; /* PlayCube's own limit */
   if (!game)
      return true;
   if (strlen(game) >= sizeof(line))
      return false;
   strcpy(line, game);
   if (     !strncmp(line, "/dev_usb", 8)
         && !strncmp(line + 11, "/ROMS/", 6))
      memcpy(line + 12, "roms", 4);
   if (!title_path(emu, "USRDIR/data", path, sizeof(path)))
      return false;
   mkdir(path, 0777);
   return   title_path(emu, "USRDIR/data/ultimo.cfg", path, sizeof(path))
         && write_line(path, line);
}

static const struct emulator emulators[] = {
   { "playcube", "PlayCube", "SCZG00001",
     "ROMS/gamecube on a FAT32 USB drive, or /dev_hdd0/GCISO", choose_playcube },
};

const struct emulator *emulator_find(const char *id)
{
   size_t i;
   for (i = 0; i < sizeof(emulators) / sizeof(emulators[0]); i++)
      if (!strcmp(emulators[i].id, id))
         return &emulators[i];
   return NULL;
}

bool emulator_installed(const struct emulator *emu, char *s, size_t len)
{
   struct stat st;
   if (title_path(emu, "USRDIR/RELOAD.SELF", s, len) && stat(s, &st) == 0)
      return true;
   return title_path(emu, "USRDIR/EBOOT.BIN", s, len)
         && stat(s, &st) == 0;
}

bool emulator_can_reach(const char *game)
{
   return   !strncmp(game, "/dev_", 5)
         && !strstr(game, ".zip#") && !strstr(game, ".7z#");
}
