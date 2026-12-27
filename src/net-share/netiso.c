/* The ps3netsrv protocol, read-only (see netiso.h).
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
 *
 * The protocol is the one of ps3netsrv (webMAN MOD's network server): a
 * 16-byte request, every number big-endian. A connection has one active
 * file and one active folder; a read names an offset, never a file.
 */
#include <string.h>

#include "netiso.h"

#define NETISO_CMD_OPEN_FILE          0x1224
#define NETISO_CMD_READ_FILE          0x1227
#define NETISO_CMD_OPEN_DIR           0x122A
#define NETISO_CMD_READ_DIR_ENTRY_V2  0x122F
#define NETISO_CMD_STAT_FILE          0x1230
#define NETISO_CMD_READ_DIR           0x1232

#define NETISO_CMD_LEN       16
/* One entry of a READ_DIR reply: size, date, folder flag, name[512] */
#define NETISO_DIR_RECORD    529
#define NETISO_DIR_NAME      512
/* The slowest a long READ_DIR reply may arrive */
#define NETISO_DIR_RATE      (256 * 1024)

static void put_u16(uint8_t *p, uint16_t v)
{
   p[0] = (uint8_t)(v >> 8);
   p[1] = (uint8_t)v;
}

static void put_u32(uint8_t *p, uint32_t v)
{
   p[0] = (uint8_t)(v >> 24);
   p[1] = (uint8_t)(v >> 16);
   p[2] = (uint8_t)(v >> 8);
   p[3] = (uint8_t)v;
}

static void put_u64(uint8_t *p, uint64_t v)
{
   put_u32(p, (uint32_t)(v >> 32));
   put_u32(p + 4, (uint32_t)v);
}

static uint16_t get_u16(const uint8_t *p)
{
   return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t get_u32(const uint8_t *p)
{
   return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
        | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t get_u64(const uint8_t *p)
{
   return ((uint64_t)get_u32(p) << 32) | (uint64_t)get_u32(p + 4);
}

void netiso_attach(struct netiso *c, const struct netiso_io *io, void *user)
{
   c->io   = io;
   c->user = user;
   c->open = true;
}

void netiso_close(struct netiso *c)
{
   if (c->open)
      c->io->close(c->user);
   c->open = false;
}

static enum netiso_result netiso_fail(struct netiso *c, enum netiso_result r)
{
   netiso_close(c);
   return r;
}

static bool netiso_send(struct netiso *c, const void *data, size_t len,
      int64_t deadline)
{
   return c->open && c->io->send(c->user, data, len, deadline) == 0;
}

static bool netiso_recv(struct netiso *c, void *data, size_t len,
      int64_t deadline)
{
   return c->open && c->io->recv(c->user, data, len, deadline) == 0;
}

/* A request that carries a path: the 16 bytes and the path in one send,
 * so a slow link never leaves the server with half a request */
static enum netiso_result netiso_send_path(struct netiso *c, unsigned opcode,
      const char *path, int64_t deadline)
{
   uint8_t msg[NETISO_CMD_LEN + NETISO_PATH_MAX];
   size_t len = path ? strlen(path) : 0;
   if (!len || len > NETISO_PATH_MAX || path[0] != '/')
      return NETISO_BAD_REQUEST;
   if (!c->open)
      return NETISO_LOST;
   memset(msg, 0, NETISO_CMD_LEN);
   put_u16(msg, (uint16_t)opcode);
   put_u16(msg + 2, (uint16_t)len);
   memcpy(msg + NETISO_CMD_LEN, path, len);
   if (!netiso_send(c, msg, NETISO_CMD_LEN + len, deadline))
      return netiso_fail(c, NETISO_LOST);
   return NETISO_OK;
}

enum netiso_result netiso_open_file(struct netiso *c, const char *path,
      int64_t deadline, int64_t *size, uint64_t *mtime)
{
   uint8_t reply[16];
   int64_t n;
   enum netiso_result r = netiso_send_path(c, NETISO_CMD_OPEN_FILE, path,
         deadline);
   if (r != NETISO_OK)
      return r;
   if (!netiso_recv(c, reply, sizeof(reply), deadline))
      return netiso_fail(c, NETISO_LOST);
   n = (int64_t)get_u64(reply);
   if (n == -1)
      /* The server drops the client after a failed open: closing here
       * keeps the next request from running into the dead connection */
      return netiso_fail(c, NETISO_NO);
   if (n < 0 || n > NETISO_SIZE_MAX)
      return netiso_fail(c, NETISO_BAD_REPLY);
   *size  = n;
   *mtime = get_u64(reply + 8);
   return NETISO_OK;
}

enum netiso_result netiso_read_file(struct netiso *c, uint64_t offset,
      void *buf, uint32_t len, int64_t deadline, uint32_t *got)
{
   uint8_t msg[NETISO_CMD_LEN];
   uint8_t reply[4];
   int32_t n;
   *got = 0;
   if (len > NETISO_READ_MAX)
      return NETISO_BAD_REQUEST;
   if (!c->open)
      return NETISO_LOST;
   memset(msg, 0, sizeof(msg));
   put_u16(msg, NETISO_CMD_READ_FILE);
   put_u32(msg + 4, len);
   put_u64(msg + 8, offset);
   if (     !netiso_send(c, msg, sizeof(msg), deadline)
         || !netiso_recv(c, reply, sizeof(reply), deadline))
      return netiso_fail(c, NETISO_LOST);
   n = (int32_t)get_u32(reply);
   if (n == -1)
      return NETISO_NO;
   /* More than was asked for would overrun the buffer, and what follows
    * a count that makes no sense cannot be told from the next reply */
   if (n < 0 || (uint32_t)n > len)
      return netiso_fail(c, NETISO_BAD_REPLY);
   if (n > 0 && !netiso_recv(c, buf, (size_t)n, deadline))
      return netiso_fail(c, NETISO_LOST);
   *got = (uint32_t)n;
   return NETISO_OK;
}

enum netiso_result netiso_stat(struct netiso *c, const char *path,
      int64_t deadline, struct netiso_stat *st)
{
   /* size, mtime, ctime, atime, folder flag */
   uint8_t reply[33];
   int64_t n;
   enum netiso_result r = netiso_send_path(c, NETISO_CMD_STAT_FILE, path,
         deadline);
   if (r != NETISO_OK)
      return r;
   if (!netiso_recv(c, reply, sizeof(reply), deadline))
      return netiso_fail(c, NETISO_LOST);
   n = (int64_t)get_u64(reply);
   if (n == -1)
      return NETISO_NO;
   if (n < 0 || n > NETISO_SIZE_MAX)
      return netiso_fail(c, NETISO_BAD_REPLY);
   st->dir   = reply[32] != 0;
   st->size  = st->dir ? 0 : n;
   st->mtime = get_u64(reply + 8);
   return NETISO_OK;
}

enum netiso_result netiso_open_dir(struct netiso *c, const char *path,
      int64_t deadline)
{
   uint8_t reply[4];
   int32_t n;
   enum netiso_result r = netiso_send_path(c, NETISO_CMD_OPEN_DIR, path,
         deadline);
   if (r != NETISO_OK)
      return r;
   if (!netiso_recv(c, reply, sizeof(reply), deadline))
      return netiso_fail(c, NETISO_LOST);
   n = (int32_t)get_u32(reply);
   if (n == -1)
      return NETISO_NO;
   if (n != 0)
      return netiso_fail(c, NETISO_BAD_REPLY);
   return NETISO_OK;
}

/* Whether a name can be a file's on the share: not empty, not too long,
 * no slash (so no way out of the folder), and not "." or ".." */
static bool netiso_name_ok(const char *name, size_t len)
{
   if (!len || len > NETISO_NAME_MAX)
      return false;
   if (memchr(name, '/', len) || memchr(name, '\0', len))
      return false;
   if (name[0] == '.' && (len == 1 || (len == 2 && name[1] == '.')))
      return false;
   return true;
}

static void netiso_entry_set(struct netiso_entry *e, int64_t size,
      uint64_t mtime, bool dir, const char *name, size_t len)
{
   e->dir   = dir;
   e->size  = dir ? 0 : size;
   e->mtime = mtime;
   e->valid = size >= 0 && size <= NETISO_SIZE_MAX && netiso_name_ok(name, len);
   if (e->valid)
   {
      memcpy(e->name, name, len);
      e->name[len] = '\0';
   }
   else
      e->name[0] = '\0';
}

enum netiso_result netiso_read_dir(struct netiso *c, int64_t deadline,
      bool (*add)(void *user, const struct netiso_entry *e), void *user,
      uint32_t *count)
{
   uint8_t msg[NETISO_CMD_LEN];
   uint8_t rec[NETISO_DIR_RECORD];
   struct netiso_entry e;
   int64_t n, i;
   bool storing = true;
   *count = 0;
   if (!c->open)
      return NETISO_LOST;
   memset(msg, 0, sizeof(msg));
   put_u16(msg, NETISO_CMD_READ_DIR);
   if (     !netiso_send(c, msg, sizeof(msg), deadline)
         || !netiso_recv(c, rec, 8, deadline))
      return netiso_fail(c, NETISO_LOST);
   n = (int64_t)get_u64(rec);
   if (n < 0 || n > NETISO_DIR_MAX)
      return netiso_fail(c, NETISO_BAD_REPLY);
   deadline += n * NETISO_DIR_RECORD * 1000 / NETISO_DIR_RATE;
   for (i = 0; i < n; i++)
   {
      const char *name = (const char*)rec + 17;
      const char *end;
      if (!netiso_recv(c, rec, sizeof(rec), deadline))
         return netiso_fail(c, NETISO_LOST);
      end = (const char*)memchr(name, '\0', NETISO_DIR_NAME);
      /* A name that fills the field has no end: left out, as any other
       * entry of the wrong shape */
      netiso_entry_set(&e, (int64_t)get_u64(rec), get_u64(rec + 8),
            rec[16] != 0, name, end ? (size_t)(end - name) : 0);
      if (e.valid && storing)
         storing = add(user, &e);
   }
   *count = (uint32_t)n;
   return NETISO_OK;
}

enum netiso_result netiso_read_dir_entries(struct netiso *c, int64_t deadline,
      unsigned batch, bool (*add)(void *user, const struct netiso_entry *e),
      void *user, uint32_t *got, bool *end)
{
   uint8_t msg[NETISO_DIR_BATCH_MAX * NETISO_CMD_LEN];
   /* size, mtime, ctime, atime, name length, folder flag */
   uint8_t reply[35];
   char name[NETISO_DIR_NAME];
   struct netiso_entry e;
   bool storing = true;
   unsigned i;
   if (!c->open)
      return NETISO_LOST;
   if (batch < 1 || batch > NETISO_DIR_BATCH_MAX)
      return NETISO_BAD_REQUEST;
   memset(msg, 0, sizeof(msg));
   for (i = 0; i < batch; i++)
      put_u16(msg + i * NETISO_CMD_LEN, NETISO_CMD_READ_DIR_ENTRY_V2);
   if (!netiso_send(c, msg, batch * NETISO_CMD_LEN, deadline))
      return netiso_fail(c, NETISO_LOST);
   /* Every request gets a reply, the ones after the folder's end too */
   for (i = 0; i < batch; i++)
   {
      int64_t size;
      unsigned len;
      if (!netiso_recv(c, reply, sizeof(reply), deadline))
         return netiso_fail(c, NETISO_LOST);
      size = (int64_t)get_u64(reply);
      if (size == -1)
      {
         *end = true;
         continue;
      }
      len = get_u16(reply + 32);
      /* No file system gives a name this long: what follows is not a name,
       * and reading it would only lose the place in the stream */
      if (size < 0 || len > sizeof(name))
         return netiso_fail(c, NETISO_BAD_REPLY);
      if (len && !netiso_recv(c, name, len, deadline))
         return netiso_fail(c, NETISO_LOST);
      if (*end)
         continue;
      (*got)++;
      netiso_entry_set(&e, size, get_u64(reply + 8), reply[34] != 0, name, len);
      if (e.valid && storing)
         storing = add(user, &e);
   }
   return NETISO_OK;
}
