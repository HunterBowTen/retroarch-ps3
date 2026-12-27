/* The network share's own calls, below the newlib hook (net_hook.c):
 * files and folders of the one configured server, by slot. Every call
 * takes the library's lock itself. Errors are negative errno values. */
#ifndef NET_SHARE_H
#define NET_SHARE_H

#define PS3_NET_SHARE_NO_SYSFS
#include "ps3_net_share.h"
#undef PS3_NET_SHARE_NO_SYSFS

#ifdef __cplusplus
extern "C" {
#endif

#define NS_FILES       64
#define NS_DIRS        16
/* A file up to this size is read whole when opened, while all such
 * files together stay under NS_SMALL_TOTAL: a disc's index (.cue, .m3u)
 * is then read without taking the connection's one active file away
 * from the disc's images */
#define NS_SMALL_FILE  (256 * 1024)
#define NS_SMALL_TOTAL (2 * 1024 * 1024)
/* The most a single request reads, and the piece a short read fetches */
#define NS_CHUNK       (64 * 1024)
/* Files read in short pieces (disc images) are read through windows of
 * this size, NS_WINDOWS of them for all open files together (1 MiB). A
 * thread of the library's own fills the windows ahead of a game that
 * reads on, up to NS_AHEAD bytes past the game's last read. */
#define NS_WINDOW      (256 * 1024)
#define NS_WINDOWS     4
#define NS_AHEAD       (512 * 1024)
/* A file not read for this long (ms) no longer keeps its windows */
#define NS_FILE_IDLE   2000
/* When the server is lost under a file that is being read, the read waits
 * this long (ms) for it to come back before it fails. After that, reads
 * of what is not in memory fail at once, and the thread asks the server
 * for what the game wanted until it answers. */
#define NS_PATIENCE    15000
/* After a failed connection, calls fail at once for this long (ms) */
#define NS_BACK_OFF    5000
/* How long the last listing answers stat calls (ms) */
#define NS_LISTING_AGE 30000
/* The most entries of one folder */
#define NS_DIR_LIMIT   20000

struct ns_info
{
   bool dir;
   int64_t size;
   uint64_t mtime;
};

/* How long a read waits for a lost server (NS_PATIENCE unless a test
 * says otherwise) */
void ns_set_patience(unsigned ms);

/* Counted since the library started, for the tests and for measuring */
struct ns_counts
{
   unsigned long ahead;    /* pieces fetched by the thread that reads ahead */
   unsigned long waited;   /* pieces a reader fetched itself */
   unsigned long from_mem; /* short reads answered from memory alone */
   unsigned long longest;  /* the longest short read, ms */
   unsigned long threads;  /* how often the thread was started */
};
void ns_counts_get(struct ns_counts *out, bool reset);

/* ps3_net_share_configure without the newlib hook */
void ns_configure(const char *host, unsigned port, unsigned timeout);

/* The part of a path below the share's root ("" or "/..."), or NULL for
 * a path that is not the share's or when no server is set */
const char *ns_rest(const char *path);

int ns_file_open(const char *rest);
int ns_file_close(int slot);
bool ns_file_valid(int slot);
/* The whole length, less only at the end of the file; never a short
 * count for a read that failed half way */
long ns_file_read(int slot, void *buf, size_t len);
int64_t ns_file_seek(int slot, int64_t pos, int whence);
int ns_file_info(int slot, struct ns_info *info);

int ns_stat(const char *rest, struct ns_info *info);

/* Lists the folder now, all of it: reading its entries afterwards cannot
 * fail */
int ns_dir_open(const char *rest);
bool ns_dir_valid(int slot);
/* 1 with the next entry, 0 at the end */
int ns_dir_next(int slot, char *name, size_t len, struct ns_info *info);
void ns_dir_rewind(int slot);
long ns_dir_tell(int slot);
void ns_dir_seek(int slot, long pos);
int ns_dir_close(int slot);

#ifdef __cplusplus
}
#endif

#endif
