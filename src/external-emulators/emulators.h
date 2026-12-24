/* RetroRSX: starts games in emulators that are PS3 applications of their own
 * SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef EMULATORS_H
#define EMULATORS_H

#include <stdbool.h>
#include <stddef.h>

struct emulator
{
   const char *id;       /* external_<id>_libretro_psl1ght.SELF */
   const char *name;
   const char *title_id; /* its folder in /dev_hdd0/game */
   const char *folders;  /* where it finds games, for the messages */
   /* Tells the emulator which game was chosen, just before it starts.
    * game: its path, or NULL when the emulator is started without one.
    * Returns false when the emulator could not be told. */
   bool (*choose)(const struct emulator *emu, const char *game);
};

/* Put before every path, for the tests; "" on the PS3 */
extern const char *emulators_root;

const struct emulator *emulator_find(const char *id);

/* Whether the emulator is installed; the path of the program to start into s:
 * its RELOAD.SELF, the plain copy made to be started by other programs, or
 * else its EBOOT.BIN */
bool emulator_installed(const struct emulator *emu, char *s, size_t len);

/* Whether another application can open this game: the NTFS and exFAT drives
 * exist only inside RetroRSX, and an archive is unpacked only by it */
bool emulator_can_reach(const char *game);

/* APP_VER in a title's PARAM.SFO ("01.00"), "" when it can't be read */
void emulator_version(const struct emulator *emu, char *s, size_t len);

#endif
