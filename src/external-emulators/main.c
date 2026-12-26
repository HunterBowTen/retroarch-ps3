/* RetroRSX: the small program that stands in for a core and starts an external
 * emulator. RetroRSX runs it like any core, with the game as its argument. It
 * tells the emulator which game was chosen and starts it, or says why it can't
 * and goes back to RetroRSX.
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * EMULATOR: the emulator's id in emulators.c. RETRORSX_ID: RetroRSX's title ID. */

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/process.h>
#include <unistd.h>

#include <np/np.h>
#include <rsx/rsx.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/msg.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>

#include "emulators.h"

SYS_PROCESS_PARAM(1001, 0x100000)

#define RETRORSX_EBOOT "/dev_hdd0/game/" RETRORSX_ID "/USRDIR/EBOOT.BIN"

static volatile bool dialog_done;
static volatile bool quit_asked;

static void on_dialog(msgButton button, void *data)
{
   (void)button;
   (void)data;
   dialog_done = true;
}

static void on_system(u64 status, u64 param, void *data)
{
   (void)param;
   (void)data;
   if (status == SYSUTIL_EXIT_GAME)
      quit_asked = true;
}

/* The system draws its dialog over the program's picture, so there has to be
 * one: a black screen, flipped until the dialog is closed. */
static void say(const char *text)
{
   gcmContextData *context = NULL;
   void *host              = memalign(1024 * 1024, 1024 * 1024);
   videoState state;
   videoResolution res;
   videoConfiguration video;
   u32 *buffer[2];
   u32 offset, i;
   u8 current = 0;

   printf("%s\n", text);
   if (     !host
         || rsxInit(&context, 0x10000, 1024 * 1024, host) != 0
         || videoGetState(0, 0, &state) != 0
         || videoGetResolution(state.displayMode.resolution, &res) != 0)
      return;
   memset(&video, 0, sizeof(video));
   video.resolution = state.displayMode.resolution;
   video.format     = VIDEO_BUFFER_FORMAT_XRGB;
   video.pitch      = res.width * 4;
   video.aspect     = state.displayMode.aspect;
   if (videoConfigure(0, &video, NULL, 0) != 0)
      return;
   gcmSetFlipMode(GCM_FLIP_VSYNC);
   for (i = 0; i < 2; i++)
   {
      if (!(buffer[i] = (u32*)rsxMemalign(64, res.width * res.height * 4)))
         return;
      memset(buffer[i], 0, res.width * res.height * 4);
      if (     rsxAddressToOffset(buffer[i], &offset) != 0
            || gcmSetDisplayBuffer(i, offset, res.width * 4, res.width, res.height) != 0)
         return;
   }
   sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, on_system, NULL);
   gcmResetFlipStatus();
   if (msgDialogOpen2(MSG_DIALOG_NORMAL | MSG_DIALOG_BTN_TYPE_OK, text,
            on_dialog, NULL, NULL) != 0)
      return;
   while (!dialog_done && !quit_asked)
   {
      int wait;
      sysUtilCheckCallback();
      if (gcmSetFlip(context, current) != 0)
         break;
      rsxFlushBuffer(context);
      gcmSetWaitFlip(context);
      for (wait = 0; wait < 500 && gcmGetFlipStatus() != 0; wait++)
         usleep(200);
      gcmResetFlipStatus();
      current ^= 1;
   }
   msgDialogAbort();
   sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
}

/* A package's EBOOT.BIN is an NPDRM program. The PS3 starts those only through
 * the NP library: the plain call is for ordinary SELFs (cores, RELOAD.SELF).
 * RPCS3 takes either. Both return only when they fail. */
static void start(const char *path)
{
   size_t len = strlen(path);
   if (len > 10 && !strcmp(path + len - 10, "/EBOOT.BIN"))
   {
      void *pool = malloc(SYS_NP_MIN_POOL_SIZE);
      s32 module = sysModuleLoad(SYSMODULE_SYSUTIL_NP);
      s32 init   = pool ? sysNpInit(SYS_NP_MIN_POOL_SIZE, pool) : -1;
      s32 ret    = sysNpDrmProcessExitSpawn(NULL, path, NULL, NULL, NULL, 0,
            1001, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
      printf("NPDRM start of %s: module 0x%08x, init 0x%08x, start 0x%08x\n",
            path, (unsigned)module, (unsigned)init, (unsigned)ret);
   }
   sysProcessExitSpawn2(path, NULL, NULL, NULL, 0, 1001,
         SYS_PROCESS_SPAWN_STACK_SIZE_1M);
}

int main(int argc, char *argv[])
{
   char program[256];
   char text[512];
   const struct emulator *emu = emulator_find(EMULATOR);
   const char *game = argc > 1 && argv[1] && argv[1][0] == '/' ? argv[1] : NULL;

   if (!emu)
      return 1;
   printf("external emulator %s, %d arguments, game %s\n", emu->id, argc, game ? game : "(none)");
   if (!emulator_installed(emu, program, sizeof(program)))
      snprintf(text, sizeof(text), "%s is not installed.\n\n"
            "RetroRSX plays these games with %s, an application of its own. "
            "Install its package, then start the game again.",
            emu->name, emu->name);
   else if (game && !emulator_can_reach(game))
      snprintf(text, sizeof(text), "%s can't open this game.\n\n"
            "It reads neither NTFS and exFAT drives nor archives. "
            "Put the game, unpacked, in %s.", emu->name, emu->folders);
   else if (!emu->choose(emu, game))
      snprintf(text, sizeof(text), "%s could not be told which game to open.\n\n"
            "Its name may be too long, or the internal drive full.", emu->name);
   else
   {
      start(program);
      snprintf(text, sizeof(text), "%s did not start.", emu->name);
   }
   say(text);
   if (!quit_asked)
      start(RETRORSX_EBOOT);
   return 0;
}
