/* A stand-in for multiMAN's RELOAD.SELF, to test RetroRSX's return to multiMAN
 * without multiMAN (see README.md). Every start appends its arguments to
 * /dev_hdd0/game/BLES80608/USRDIR/multiman-stub.log. If /dev_hdd0/game/BLES80608/USRDIR/multiman-stub-launch.txt
 * exists, it is read and deleted, and its first line (a core SELF) is started
 * with the other lines as arguments, the way multiMAN's Retro column starts a
 * core: sysProcessExitSpawn2 with the ROM path as the only argument. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000)

#define LOG_FILE    "/dev_hdd0/game/BLES80608/USRDIR/multiman-stub.log"
#define LAUNCH_FILE "/dev_hdd0/game/BLES80608/USRDIR/multiman-stub-launch.txt"
#define MAX_ARGS    8

static char lines[MAX_ARGS + 1][1024];

int main(int argc, char *argv[])
{
   int i, n = 0;
   FILE *f = fopen(LOG_FILE, "a");

   if (f)
   {
      fprintf(f, "multiman-stub started: argc=%d", argc);
      for (i = 0; i < argc; i++)
         fprintf(f, " argv[%d]=\"%s\"", i, argv[i] ? argv[i] : "(null)");
      fprintf(f, "\n");
   }
   printf("multiman-stub started: argc=%d argv[0]=%s\n", argc,
         argc > 0 && argv[0] ? argv[0] : "(none)");

   FILE *l = fopen(LAUNCH_FILE, "rb");
   if (l)
   {
      static char buf[sizeof(lines)];
      size_t len = fread(buf, 1, sizeof(buf) - 1, l);
      char *p    = buf;

      fclose(l);
      unlink(LAUNCH_FILE);
      buf[len] = '\0';
      while (n <= MAX_ARGS && *p)
      {
         size_t line = strcspn(p, "\r\n");
         if (line > 0 && line < sizeof(lines[n]))
         {
            memcpy(lines[n], p, line);
            lines[n++][line] = '\0';
         }
         p += line;
         p += strspn(p, "\r\n");
      }
      if (f)
         fprintf(f, "multiman-stub read %u bytes, %d lines from %s\n",
               (unsigned)len, n, LAUNCH_FILE);
   }

   if (n > 0)
   {
      const char *spawn_argv[MAX_ARGS + 1];

      for (i = 1; i < n; i++)
         spawn_argv[i - 1] = lines[i];
      spawn_argv[n - 1] = NULL;
      if (f)
      {
         fprintf(f, "multiman-stub launching %s with %d argument(s)\n",
               lines[0], n - 1);
         fclose(f);
         f = NULL;
      }
      printf("multiman-stub launching %s\n", lines[0]);
      sysProcessExitSpawn2(lines[0], n > 1 ? spawn_argv : NULL, NULL,
            NULL, 0, 64, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
      /* only on failure */
      f = fopen(LOG_FILE, "a");
      if (f)
         fprintf(f, "multiman-stub: the launch failed\n");
   }

   if (f)
      fclose(f);
   return 0;
}
