/* What the game lists' start-up code does with lists of a PS3 Net Server share: run it only through
 * scripts/playlists-test.sh, which does so in a container. The share's library (src/net-share) is set to a
 * server, as RetroRSX has it once the settings are read, and every file call on a path below /ps3net:/ is
 * sent to it, as newlib sends it on the PS3. Prints how many such calls the start made and how many times
 * the library tried to connect: both must be 0, or a start waits for a server that is switched off. */
#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <ps3_usb_drives.h>
#include "defaults.h"

void ps3_user_playlists_seed(const char *root);

/* src/net-share and tests/net-share/host_calls.c */
void ps3_net_share_configure(const char *host, unsigned port, unsigned timeout);
extern unsigned long ns_port_connects;
int t_stat(const char *path, struct stat *st);
extern __thread int t_errno;

struct defaults g_defaults;
static unsigned long share_calls;

size_t ps3_usb_drives_list(struct ps3_usb_drive *out, size_t max)
{
   (void)out;
   (void)max;
   return 0;
}

/* A call on the share: counted, and made (as a stat, which connects like any other call) */
static int on_share(const char *path)
{
   struct stat st;
   if (!path || strncmp(path, "/ps3net:", 8))
      return 0;
   share_calls++;
   t_stat(path, &st);
   errno = t_errno ? t_errno : ENOENT;
   return 1;
}

#define REAL(type, name, ...) \
   static type (*real)(__VA_ARGS__); \
   if (!real) real = (type (*)(__VA_ARGS__))dlsym(RTLD_NEXT, name)

int stat(const char *path, struct stat *st)
{
   REAL(int, "stat", const char*, struct stat*);
   return on_share(path) ? -1 : real(path, st);
}

int lstat(const char *path, struct stat *st)
{
   REAL(int, "lstat", const char*, struct stat*);
   return on_share(path) ? -1 : real(path, st);
}

int access(const char *path, int mode)
{
   REAL(int, "access", const char*, int);
   return on_share(path) ? -1 : real(path, mode);
}

DIR *opendir(const char *path)
{
   REAL(DIR*, "opendir", const char*);
   return on_share(path) ? NULL : real(path);
}

FILE *fopen(const char *path, const char *mode)
{
   REAL(FILE*, "fopen", const char*, const char*);
   return on_share(path) ? NULL : real(path, mode);
}

int open(const char *path, int flags, ...)
{
   va_list ap;
   int mode;
   REAL(int, "open", const char*, int, ...);
   va_start(ap, flags);
   mode = va_arg(ap, int);
   va_end(ap);
   return on_share(path) ? -1 : real(path, flags, mode);
}

int main(void)
{
   /* Nothing listens on the discard port: a try to connect is refused at once, and counted */
   ps3_net_share_configure("127.0.0.1", 9, 1);
   snprintf(g_defaults.dirs[DEFAULT_DIR_PLAYLIST],
         sizeof(g_defaults.dirs[DEFAULT_DIR_PLAYLIST]), "/lists");
   ps3_user_playlists_seed("/pkg");
   printf("calls=%lu connects=%lu\n", share_calls, ns_port_connects);
   return 0;
}
