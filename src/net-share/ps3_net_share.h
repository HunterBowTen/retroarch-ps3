/* Games from a PS3 Net Server (ps3netsrv) share on the home network, for
 * RetroRSX, read-only.
 *
 * The share of the one server set with ps3_net_share_configure() appears
 * as the folder /ps3net:/. Once a server is set, newlib's file calls
 * (open, fopen, stat, opendir and the rest) take paths below it, in
 * RetroArch and in the core alike; every other path goes on as before, to
 * the NTFS and exFAT drives' code or to the system. The ps3_net_fs_* calls
 * do the same for code that calls the system's sysFs functions itself.
 *
 * Nothing here contacts the server before a path below /ps3net:/ is used.
 * Everything goes over one connection, because the server keeps only one
 * per client address. Nothing is ever written to the share. The protocol
 * has no password and no encryption: for a home network only.
 */
#ifndef PS3_NET_SHARE_H
#define PS3_NET_SHARE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The share's folder, without and with its slash */
#define PS3_NET_SHARE_ROOT      "/ps3net:"
#define PS3_NET_SHARE_ROOT_DIR  "/ps3net:/"

#define PS3_NET_SHARE_PORT          38008
#define PS3_NET_SHARE_TIMEOUT       3    /* seconds */
#define PS3_NET_SHARE_TIMEOUT_MIN   1
#define PS3_NET_SHARE_TIMEOUT_MAX   10

/* Why the share could not be used */
enum ps3_net_share_error
{
   PS3_NET_SHARE_OK = 0,
   PS3_NET_SHARE_NOT_SET,      /* no server address is set */
   PS3_NET_SHARE_NO_NETWORK,   /* the console is not connected to a network */
   PS3_NET_SHARE_BAD_ADDRESS,  /* the server's name is not known */
   PS3_NET_SHARE_UNREACHABLE,  /* nothing answered in time */
   PS3_NET_SHARE_REFUSED,      /* a computer is there, no server on the port */
   PS3_NET_SHARE_LOST,         /* the connection was closed, or went silent */
   PS3_NET_SHARE_BAD_REPLY,    /* what answers is not a PS3 Net Server */
   PS3_NET_SHARE_NOT_FOUND     /* the file or folder is not on the share */
};

/* Whether an address can be a server's: a host name or an IPv4 address,
 * with no scheme, port, path or blank in it */
bool ps3_net_share_address_ok(const char *host);

/* Sets the server: host name or IPv4 address, TCP port (0 for the
 * default), seconds to wait for it (kept between 1 and 10). An empty or
 * unusable host turns the share off. The first call with a host takes
 * over newlib's file calls. A change closes the connection; files open on
 * the old server read as errors. Contacts nobody. */
void ps3_net_share_configure(const char *host, unsigned port,
      unsigned timeout);

/* Whether a server is set */
bool ps3_net_share_enabled(void);

/* Whether a path is below /ps3net:/ and a server is set */
bool ps3_net_share_handles(const char *path);

/* Closes the connection, before the program is replaced by another: the
 * next one connects when it needs the share. Open files go on working,
 * over a new connection. */
void ps3_net_share_close(void);

/* After a failed connection, every call fails at once for five seconds,
 * so a program that tries ten files waits once. A user's own action
 * (opening the share, starting a game, a test) calls this to try the
 * server again now. */
void ps3_net_share_wake(void);

/* The bytes the library holds right now: the windows through which disc
 * images are read (1 MiB at most), small files kept whole (2 MiB at
 * most) and the folder lists in use. */
size_t ps3_net_share_memory(void);

/* How many calls failed because the server could not be reached or the
 * connection broke ("not found" is not one). A scan compares the count
 * before and after: a folder that failed to open looks like an empty one
 * to RetroArch. */
unsigned long ps3_net_share_errors(void);

/* Why the last such call failed */
enum ps3_net_share_error ps3_net_share_last_error(void);

/* How long ago that was, in ms; a very large number when none has */
unsigned long ps3_net_share_error_age(void);

/* Whether the last folder listed had more entries than could be read
 * (the server gives at most 4,096 in one reply; the library reads at
 * most 20,000) */
bool ps3_net_share_listing_cut(void);

struct ps3_net_share_probe
{
   enum ps3_net_share_error error;
   unsigned entries;   /* files and folders in the share's root */
   /* The share's game folders as they are spelt there ("" when missing):
    * the server's file system may tell "ROMS" from "Roms" */
   char roms[16];
   char psxiso[16];
};

/* Connects now, lists the share's root and looks for ROMS and PSXISO.
 * Waits at most one timeout. */
void ps3_net_share_probe(struct ps3_net_share_probe *out);

/* Where the library's messages go (one line each, no newline); none by
 * default. */
extern void (*ps3_net_share_log)(const char *msg);

/* Starts the console's network before the first connection: set it to
 * RetroArch's network_init. It can take seconds when no network is
 * connected, which is why it is not called before the share is used. */
void ps3_net_share_set_network_init(int (*init)(void));

#ifndef PS3_NET_SHARE_NO_SYSFS
#include <ppu-types.h>
#include <lv2/sysfs.h>
/* For code that calls sysFsStat, sysFsOpendir, sysFsReaddir and
 * sysFsClosedir itself: true when the path or the descriptor is the
 * share's, with the call's result in *ret; false to make the system's (or
 * the USB drives') call as before. */
bool ps3_net_fs_stat(const char *path, sysFSStat *st, s32 *ret);
bool ps3_net_fs_opendir(const char *path, s32 *fd, s32 *ret);
bool ps3_net_fs_readdir(s32 fd, sysFSDirent *entry, u64 *nread, s32 *ret);
bool ps3_net_fs_closedir(s32 fd, s32 *ret);
#endif

#ifdef __cplusplus
}
#endif

#endif
