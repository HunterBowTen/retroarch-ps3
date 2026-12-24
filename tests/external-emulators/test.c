/* What the external emulators' launchers write for each emulator, on a
 * copy of the PS3's folders under the directory given as argument. */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "emulators.h"

static int failed;
static char root[512];

static void check(const char *name, bool ok)
{
   failed += !ok;
   printf("%s%s\n", ok ? "ok    " : "FAIL  ", name);
}

static const char *at(const char *path)
{
   static char s[1024];
   snprintf(s, sizeof(s), "%s/dev_hdd0/game/%s", root, path);
   return s;
}

static const char *content(const char *path)
{
   static char s[1024];
   size_t n = 0;
   FILE *f = fopen(at(path), "rb");
   if (!f)
      return "(none)";
   n = fread(s, 1, sizeof(s) - 1, f);
   fclose(f);
   s[n] = '\0';
   return s;
}

/* A PARAM.SFO with TITLE and APP_VER, as the sfo tool lays them out */
static void put_version(const char *title, const char *version)
{
   unsigned char s[20 + 32 + 16 + 24] = "\0PSF\1\1";
   char path[64];
   FILE *f;
   s[8]  = 52; s[12] = 68; s[16] = 2;
   s[20] = 0;  s[24] = 6;  s[28] = 8;  s[32] = 0;
   s[36] = 8;  s[40] = 6;  s[44] = 8;  s[48] = 8;
   memcpy(s + 52, "APP_VERX\0", 8); /* a key that only starts the same */
   memcpy(s + 60, "APP_VER", 8);
   memcpy(s + 68, "99.99", 6);
   memcpy(s + 76, version, 6);
   snprintf(path, sizeof(path), "%s/PARAM.SFO", title);
   if ((f = fopen(at(path), "wb")))
   {
      fwrite(s, 1, sizeof(s), f);
      fclose(f);
   }
}

int main(int argc, char *argv[])
{
   const struct emulator *cube = emulator_find("playcube");
   const struct emulator *dc   = emulator_find("notdc");
   char path[1024];
   char name[400];
   char version[16];
   const struct emulator *n64  = emulator_find("salsa64");
   if (argc < 2 || !cube || !dc || !n64)
      return 1;
   snprintf(root, sizeof(root), "%s", argv[1]);
   emulators_root = root;

   check("unknown emulator", !emulator_find("snes9x"));
   check("not installed", !emulator_installed(cube, path, sizeof(path)));
   snprintf(path, sizeof(path), "%s/dev_hdd0", root); mkdir(path, 0777);
   snprintf(path, sizeof(path), "%s/dev_hdd0/game", root); mkdir(path, 0777);
   mkdir(at("SCZG00001"), 0777); mkdir(at("SCZG00001/USRDIR"), 0777);
   mkdir(at("NOTDC0000"), 0777);
   fclose(fopen(at("SCZG00001/USRDIR/EBOOT.BIN"), "wb"));
   check("installed", emulator_installed(cube, path, sizeof(path))
         && !strcmp(path, at("SCZG00001/USRDIR/EBOOT.BIN")));

   check("PlayCube without a game changes nothing", cube->choose(cube, NULL)
         && !strcmp(content("SCZG00001/USRDIR/data/ultimo.cfg"), "(none)"));
   check("PlayCube, USB: ROMS as PlayCube finds it", cube->choose(cube, "/dev_usb001/ROMS/gamecube/A ROMS b.iso")
         && !strcmp(content("SCZG00001/USRDIR/data/ultimo.cfg"), "/dev_usb001/roms/gamecube/A ROMS b.iso\n"));
   check("PlayCube, internal drive", cube->choose(cube, "/dev_hdd0/GCISO/Sub/B.rvz")
         && !strcmp(content("SCZG00001/USRDIR/data/ultimo.cfg"), "/dev_hdd0/GCISO/Sub/B.rvz\n"));
   memset(name, 'a', sizeof(name) - 1);
   memcpy(name, "/dev_usb000/", 12);
   name[sizeof(name) - 1] = '\0';
   check("PlayCube, name too long: refused, file kept", !cube->choose(cube, name)
         && !strcmp(content("SCZG00001/USRDIR/data/ultimo.cfg"), "/dev_hdd0/GCISO/Sub/B.rvz\n"));

   put_version("NOTDC0000", "00.83");
   emulator_version(dc, version, sizeof(version));
   check("version read", !strcmp(version, "00.83"));
   check("NotDC 0.8.3 gets no roms.txt", dc->choose(dc, "/dev_usb000/ROMS/dreamcast/a.gdi")
         && !strcmp(content("NOTDC0000/roms.txt"), "(none)"));
   put_version("NOTDC0000", "00.84");
   check("a later NotDC gets it", dc->choose(dc, "/dev_usb000/ROMS/dreamcast/a.gdi")
         && !strcmp(content("NOTDC0000/roms.txt"), "/dev_usb000/ROMS/dreamcast/a.gdi\n"));
   check("NotDC without a game: an old roms.txt goes", dc->choose(dc, NULL)
         && !strcmp(content("NOTDC0000/roms.txt"), "(none)"));
   fclose(fopen(at("NOTDC0000/PARAM.SFO"), "wb"));
   check("unreadable version: no roms.txt", dc->choose(dc, "/dev_usb000/a.gdi")
         && !strcmp(content("NOTDC0000/roms.txt"), "(none)"));

   mkdir(at("SLSA00064"), 0777); mkdir(at("SLSA00064/USRDIR"), 0777);
   check("Salsa64: the game in rom.txt", n64->choose(n64, "/dev_usb000/ROMS/n64/a.z64")
         && !strcmp(content("SLSA00064/rom.txt"), "/dev_usb000/ROMS/n64/a.z64\n"));
   check("Salsa64 without a game: an old rom.txt goes", n64->choose(n64, NULL)
         && !strcmp(content("SLSA00064/rom.txt"), "(none)"));
   check("Salsa64, name too long: refused", !n64->choose(n64, name)
         && !strcmp(content("SLSA00064/rom.txt"), "(none)"));

   fclose(fopen(at("SCZG00001/USRDIR/RELOAD.SELF"), "wb"));
   check("RELOAD.SELF goes before EBOOT.BIN", emulator_installed(cube, path, sizeof(path))
         && !strcmp(path, at("SCZG00001/USRDIR/RELOAD.SELF")));
   check("reach: USB and internal drives", emulator_can_reach("/dev_usb000/a.iso") && emulator_can_reach("/dev_hdd0/a.iso"));
   check("reach: not NTFS, exFAT or archives", !emulator_can_reach("/ntfs1a:/a.iso") && !emulator_can_reach("/exfat1:/a.iso")
         && !emulator_can_reach("/dev_usb000/a.zip#a.iso"));
   printf("%d failed\n", failed);
   return failed != 0;
}
