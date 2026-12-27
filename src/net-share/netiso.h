/* The ps3netsrv protocol, read-only: one request and its reply at a time
 * over a connection the caller gives. No state of its own, no globals.
 *
 * Copyright (C) 2026 The RetroArch team (the request packing, from the
 * ps3net client Olliek5 wrote for RetroRSX), and the RetroRSX authors.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to permit
 * persons to whom the Software is furnished to do so, subject to the
 * following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN
 * NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 * DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE
 * USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
#ifndef NETISO_H
#define NETISO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NETISO_PORT       38008
/* The server takes paths up to about 510 bytes and names up to 255 */
#define NETISO_PATH_MAX   500
#define NETISO_NAME_MAX   255
/* The server reads at most 4 MiB a request */
#define NETISO_READ_MAX   (4u * 1024 * 1024)
/* The most entries one READ_DIR reply may announce. The server stops at
 * 4,096 and does not say that it did. */
#define NETISO_DIR_MAX    20000
/* The server's cut-off, for the caller to notice a cut list */
#define NETISO_DIR_SERVER_MAX 4096
/* No file on a share is larger than this (1 TiB): a larger size is a
 * broken reply */
#define NETISO_SIZE_MAX   ((int64_t)1 << 40)

enum netiso_result
{
   NETISO_OK = 0,
   /* The server answered, and the answer is "no": no such file or
    * folder, the end of a listing, a read it refused */
   NETISO_NO,
   /* Nothing, or not all of it, came before the deadline, or the
    * connection was closed: the connection is closed now */
   NETISO_LOST,
   /* The reply cannot be a reply to the request: closed as well */
   NETISO_BAD_REPLY,
   /* The request was not sent: a path too long, a read too large */
   NETISO_BAD_REQUEST
};

/* How the bytes travel. Deadlines are absolute, on the caller's clock,
 * in milliseconds. send and recv move the whole length or fail (-1). */
struct netiso_io
{
   int (*send)(void *user, const void *data, size_t len, int64_t deadline);
   int (*recv)(void *user, void *data, size_t len, int64_t deadline);
   void (*close)(void *user);
};

struct netiso
{
   const struct netiso_io *io;
   void *user;
   bool open;
};

struct netiso_stat
{
   int64_t size;     /* 0 for a folder */
   uint64_t mtime;
   bool dir;
};

struct netiso_entry
{
   int64_t size;
   uint64_t mtime;
   bool dir;
   /* False for an entry to leave out: a name that is empty, too long, or
    * holds a zero byte or a slash, or a size below zero */
   bool valid;
   char name[NETISO_NAME_MAX + 1];
};

/* Marks the connection as usable; the caller has connected it */
void netiso_attach(struct netiso *c, const struct netiso_io *io, void *user);
/* Closes it, if open */
void netiso_close(struct netiso *c);

/* Every call below is one exchange with one deadline for the whole of it.
 * After NETISO_LOST and NETISO_BAD_REPLY the connection is closed: a late
 * reply can then never be taken for the answer to a later request. */

/* Makes path the connection's one active file. NETISO_NO also closes the
 * connection: the server drops a client whose open failed. */
enum netiso_result netiso_open_file(struct netiso *c, const char *path,
      int64_t deadline, int64_t *size, uint64_t *mtime);
/* Reads the active file: *got is less than len only at its end */
enum netiso_result netiso_read_file(struct netiso *c, uint64_t offset,
      void *buf, uint32_t len, int64_t deadline, uint32_t *got);
enum netiso_result netiso_stat(struct netiso *c, const char *path,
      int64_t deadline, struct netiso_stat *st);
/* Makes path the connection's one active folder */
enum netiso_result netiso_open_dir(struct netiso *c, const char *path,
      int64_t deadline);
/* The whole active folder in one reply, each entry given to add as it
 * arrives (add returns false to stop storing; the rest is still read).
 * The reply can be 2 MiB: once its length is known, the deadline moves by
 * the time that length takes at 256 KiB a second. *count is how many
 * entries the server sent. */
enum netiso_result netiso_read_dir(struct netiso *c, int64_t deadline,
      bool (*add)(void *user, const struct netiso_entry *e), void *user,
      uint32_t *count);
/* The active folder's next entries, asked for one by one: batch requests
 * are sent together and their replies read, because the server sends each
 * reply in two parts and one request at a time waits on the network's
 * delayed acknowledgements, tens of milliseconds an entry. Adds to *got
 * the entries read, and sets *end at the folder's end. The server also
 * ends the listing at an entry it cannot read, and its read-only builds do
 * not know this request: they close the connection. */
#define NETISO_DIR_BATCH_MAX 64
enum netiso_result netiso_read_dir_entries(struct netiso *c, int64_t deadline,
      unsigned batch, bool (*add)(void *user, const struct netiso_entry *e),
      void *user, uint32_t *got, bool *end);

#ifdef __cplusplus
}
#endif

#endif
