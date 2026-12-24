/* RetroRSX: the external emulators, and how each is told which game to open
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * To add one: a row in the table below, info/external_<id>_libretro.info, and
 * its game list in scripts/playlists.py. See docs/internal/external-emulators.md. */

#include <stdint.h>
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

/* NotDC 0.8.3 always opens its own disc browser. Its author promised that the
 * next version opens the game named in roms.txt, beside its PARAM.SFO
 * (github.com/Mayo1970/NotDC-PS3/issues/260). 0.8.3 would leave the file
 * there, for a later version to open by surprise, so it gets none. */
static bool choose_notdc(const struct emulator *emu, const char *game)
{
   char path[512];
   char version[16];
   if (!title_path(emu, "roms.txt", path, sizeof(path)))
      return false;
   unlink(path);
   emulator_version(emu, version, sizeof(version));
   if (!game || strcmp(version, "00.83") <= 0)
      return true;
   return write_line(path, game);
}

/* Salsa64 0.2.9 and later open the game named in rom.txt, beside the PARAM.SFO,
 * and delete the file. They take it as an argument too, but then they leave an
 * old rom.txt there; webMAN MOD uses the file, and its author tested the file
 * on a PS3 (docs/uso-ps3.md, issue 25 in github.com/ricowp81/Salsa64). */
static bool choose_salsa64(const struct emulator *emu, const char *game)
{
   char path[512];
   if (!title_path(emu, "rom.txt", path, sizeof(path)))
      return false;
   unlink(path);
   if (!game)
      return true;
   return strlen(game) <= 250 && write_line(path, game); /* its own limit */
}

static const struct emulator emulators[] = {
   { "playcube", "PlayCube", "SCZG00001",
     "ROMS/gamecube on a FAT32 USB drive, or /dev_hdd0/GCISO", choose_playcube },
   { "notdc", "NotDC", "NOTDC0000",
     "ROMS/dreamcast on a FAT32 USB drive, or /dev_hdd0/data/NotDC/discs", choose_notdc },
   { "salsa64", "Salsa64", "SLSA00064",
     "ROMS/n64 on a FAT32 USB drive, or /dev_hdd0/salsa64", choose_salsa64 },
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

static uint32_t le(const unsigned char *p, int bytes)
{
   uint32_t v = 0;
   while (bytes--)
      v = (v << 8) | p[bytes];
   return v;
}

void emulator_version(const struct emulator *emu, char *s, size_t len)
{
   unsigned char sfo[4096];
   char path[512];
   size_t size = 0;
   uint32_t keys, data, count, i;
   FILE *f;

   *s = '\0';
   if (     !title_path(emu, "PARAM.SFO", path, sizeof(path))
         || !(f = fopen(path, "rb")))
      return;
   size = fread(sfo, 1, sizeof(sfo), f);
   fclose(f);
   if (size < 20 || memcmp(sfo, "\0PSF", 4))
      return;
   keys  = le(sfo + 8, 4);
   data  = le(sfo + 12, 4);
   count = le(sfo + 16, 4);
   for (i = 0; i < count && 20 + (i + 1) * 16 <= size; i++)
   {
      const unsigned char *entry = sfo + 20 + i * 16;
      uint32_t key   = le(entry, 2);
      uint32_t bytes = le(entry + 4, 4);
      uint32_t value = le(entry + 12, 4);
      if (     keys > size || key > size - keys
            || size - keys - key < sizeof("APP_VER")
            || memcmp(sfo + keys + key, "APP_VER", sizeof("APP_VER")))
         continue;
      if (     data > size || value > size - data
            || bytes > size - data - value)
         return;
      if (bytes >= len)
         bytes = (uint32_t)len - 1;
      memcpy(s, sfo + data + value, bytes);
      s[bytes] = '\0';
      return;
   }
}
