/* Games from a PS3 Net Server share, read-only: the files and folders of
 * the one configured server (see ps3_net_share.h and net_share.h).
 *
 * The server keeps one connection per client address and closes the older
 * one when a second arrives, and a connection has one active file. So
 * everything here shares a single connection: an open file is a path, a
 * size, a date and a position, and it is made the server's active file
 * again whenever another file was read in between. After any exchange that
 * failed the connection is closed and made anew, so a reply that comes
 * late is never taken for the answer to a later request.
 *
 * A file that is read in short pieces, as a disc image is, is read through
 * windows (ns_wins). A read whose bytes are in a window takes only the
 * second, short lock (ns_port_mem_lock) and never waits for the network.
 * A thread of the library's own (ns_ahead_thread) fetches the pieces that
 * follow a game's last read, one request at a time under the first lock,
 * and gives way to whoever waits for that lock.
 *
 * Under the second lock: a file's pos, last_at, read_at and ahead, and the
 * windows' f, at, have and used. A window is given to another stretch, and
 * a file's used, dead and data are changed, under both locks.
 */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "net_share.h"
#include "netiso.h"
#include "ns_port.h"

/* A folder's entries are kept in blocks of this size */
#define NS_BLOCK 32768

struct ns_ent
{
   int64_t size;
   uint64_t mtime;
   uint8_t dir;
   char name[1];
};

struct ns_block
{
   struct ns_block *next;
   size_t used;
};

/* A folder as it was when listed. Open folders and the stat answers
 * share it; it is freed when the last of them lets go. */
struct ns_listing
{
   int refs;
   char path[NETISO_PATH_MAX + 1];
   int64_t when;
   struct ns_ent **ents;   /* sorted by name */
   unsigned count, cap;
   uint32_t server_count;
   bool cut;               /* the folder holds more than was read */
   bool nomem;
   struct ns_block *blocks;
};

struct ns_file
{
   bool used;
   bool dead;        /* changed on the server, or of a server no longer set */
   char *path;
   int64_t size;
   uint64_t mtime;
   int64_t pos;
   uint8_t *data;    /* the whole of a small file */
   int64_t last_at;  /* where the last short read ended; -1: none yet */
   int64_t read_at;  /* when that was */
   bool ahead;       /* short reads follow one another: read ahead of */
};

/* A stretch of a file, in pieces of NS_CHUNK bytes that are there or not */
struct ns_win
{
   struct ns_file *f;   /* NULL: free */
   int64_t at;          /* a multiple of NS_WINDOW */
   unsigned have;       /* bit n: piece n is in data */
   int64_t used;        /* when it was taken or last read from */
   uint8_t *data;
};

struct ns_dir
{
   bool used;
   struct ns_listing *list;
   unsigned pos;
};

static struct
{
   bool set;
   char host[64];
   unsigned port;
   unsigned timeout;   /* ms */
} ns_cfg;

void (*ps3_net_share_log)(const char *msg) = NULL;

static struct netiso ns_conn;
static int ns_sock = -1;
static struct ns_file ns_files[NS_FILES];
static struct ns_dir ns_dirs[NS_DIRS];
/* The file the server has open on this connection */
static struct ns_file *ns_active;
/* Until when calls fail without trying to connect, and with what */
static int64_t ns_retry_at;
static enum ps3_net_share_error ns_retry_error;
static unsigned long ns_error_count;
static enum ps3_net_share_error ns_last_error;
static int64_t ns_error_at;
static size_t ns_small_bytes;
static struct ns_win ns_wins[NS_WINDOWS];
static bool ns_ahead_running, ns_ahead_stop;
/* A read has waited for the server in vain, and no request has succeeded
 * since: reads do not wait again */
static int ns_outage_flag;
#define ns_outage          (__atomic_load_n(&ns_outage_flag, __ATOMIC_RELAXED) != 0)
#define ns_outage_set(on)  __atomic_store_n(&ns_outage_flag, (on) ? 1 : 0, __ATOMIC_RELAXED)
static unsigned ns_patience_ms = NS_PATIENCE;
static struct ns_counts ns_count;

void ns_set_patience(unsigned ms)
{
   ns_port_lock();
   ns_patience_ms = ms;
   ns_outage_set(false);
   ns_port_unlock();
}

void ns_counts_get(struct ns_counts *out, bool reset)
{
   ns_port_mem_lock();
   *out = ns_count;
   if (reset)
      memset(&ns_count, 0, sizeof(ns_count));
   ns_port_mem_unlock();
}
static struct ns_listing *ns_recent;
static bool ns_recent_cut;

static void ns_say(const char *fmt, ...)
{
   char msg[256];
   va_list ap;
   if (!ps3_net_share_log)
      return;
   va_start(ap, fmt);
   vsnprintf(msg, sizeof(msg), fmt, ap);
   va_end(ap);
   ps3_net_share_log(msg);
}

static const char *ns_error_text(enum ps3_net_share_error e)
{
   switch (e)
   {
      case PS3_NET_SHARE_NOT_SET:     return "no server is set";
      case PS3_NET_SHARE_NO_NETWORK:  return "the network is not connected";
      case PS3_NET_SHARE_BAD_ADDRESS: return "the server's name is not known";
      case PS3_NET_SHARE_UNREACHABLE: return "the server does not answer";
      case PS3_NET_SHARE_REFUSED:     return "nothing listens on this port";
      case PS3_NET_SHARE_LOST:        return "the connection was closed";
      case PS3_NET_SHARE_BAD_REPLY:   return "the answer is not a PS3 Net Server's";
      case PS3_NET_SHARE_NOT_FOUND:   return "not found";
      default:                        return "ok";
   }
}

/* ---- the connection ---- */

static int ns_io_send(void *user, const void *data, size_t len, int64_t deadline)
{
   (void)user;
   return ns_port_send(ns_sock, data, len, deadline);
}

static int ns_io_recv(void *user, void *data, size_t len, int64_t deadline)
{
   (void)user;
   return ns_port_recv(ns_sock, data, len, deadline);
}

static void ns_io_close(void *user)
{
   (void)user;
   ns_port_close(ns_sock);
   ns_sock = -1;
}

static const struct netiso_io ns_io = { ns_io_send, ns_io_recv, ns_io_close };

static void ns_drop(void)
{
   netiso_close(&ns_conn);
   ns_active = NULL;
}

static enum ps3_net_share_error ns_connect(int64_t deadline)
{
   enum ps3_net_share_error e;
   if (ns_conn.open)
      return PS3_NET_SHARE_OK;
   ns_active = NULL;
   if (!ns_cfg.set)
      return PS3_NET_SHARE_NOT_SET;
   if (ns_retry_at && ns_port_now() < ns_retry_at)
      return ns_retry_error;
   switch (ns_port_connect(ns_cfg.host, ns_cfg.port, deadline, &ns_sock))
   {
      case NS_PORT_CONNECTED:
         ns_retry_at = 0;
         netiso_attach(&ns_conn, &ns_io, NULL);
         return PS3_NET_SHARE_OK;
      case NS_PORT_NO_NETWORK:  e = PS3_NET_SHARE_NO_NETWORK;  break;
      case NS_PORT_BAD_ADDRESS: e = PS3_NET_SHARE_BAD_ADDRESS; break;
      case NS_PORT_REFUSED:     e = PS3_NET_SHARE_REFUSED;     break;
      default:                  e = PS3_NET_SHARE_UNREACHABLE; break;
   }
   ns_sock        = -1;
   ns_retry_error = e;
   ns_retry_at    = ns_port_now() + NS_BACK_OFF;
   ns_say("%s:%u: %s", ns_cfg.host, ns_cfg.port, ns_error_text(e));
   return e;
}

/* One or more exchanges that belong together, to be run again from the
 * start on a new connection */
typedef enum netiso_result (*ns_step)(void *arg, int64_t deadline);

/* Runs a step within one timeout. When the connection turns out to be
 * closed (the server was restarted, or another program on this console
 * connected to it) and at least half the time is left, connects again and
 * runs the step once more. Returns OK, NOT_FOUND for the server's "no",
 * or why the server could not be used, which is then counted. */
static enum ps3_net_share_error ns_run(ns_step step, void *arg)
{
   int64_t deadline = ns_port_now() + ns_cfg.timeout;
   enum ps3_net_share_error e;
   int attempt;
   for (attempt = 0;; attempt++)
   {
      enum netiso_result r;
      if ((e = ns_connect(deadline)) != PS3_NET_SHARE_OK)
         break;
      r = step(arg, deadline);
      if (!ns_conn.open)
         ns_active = NULL;
      if (r == NETISO_OK)
      {
         if (ns_outage)
            ns_say("%s:%u: the server answers again", ns_cfg.host, ns_cfg.port);
         ns_outage_set(false);
         return PS3_NET_SHARE_OK;
      }
      if (r == NETISO_NO || r == NETISO_BAD_REQUEST)
         return PS3_NET_SHARE_NOT_FOUND;
      e = (r == NETISO_BAD_REPLY) ? PS3_NET_SHARE_BAD_REPLY : PS3_NET_SHARE_LOST;
      if (     r == NETISO_BAD_REPLY || attempt
            || deadline - ns_port_now() < (int64_t)ns_cfg.timeout / 2)
      {
         ns_say("%s:%u: %s", ns_cfg.host, ns_cfg.port, ns_error_text(e));
         break;
      }
   }
   ns_error_count++;
   ns_last_error = e;
   ns_error_at   = ns_port_now();
   return e;
}

/* ---- paths ---- */

const char *ns_rest(const char *path)
{
   static const size_t root = sizeof(PS3_NET_SHARE_ROOT) - 1;
   if (     !path || !ns_cfg.set
         || strncmp(path, PS3_NET_SHARE_ROOT, root)
         || (path[root] != '\0' && path[root] != '/'))
      return NULL;
   return path + root;
}

/* The server's path of what follows the share's root: one slash between
 * names, none at the end, "/" for the root. A ".." is refused rather than
 * followed, and so is the prefix that makes the server build a disc image
 * of a folder. */
static int ns_server_path(const char *rest, char *out)
{
   size_t len = 0;
   while (*rest)
   {
      const char *end;
      size_t n;
      while (*rest == '/')
         rest++;
      if (!*rest)
         break;
      if (!(end = strchr(rest, '/')))
         end = rest + strlen(rest);
      n = (size_t)(end - rest);
      if (n == 1 && rest[0] == '.')
      {
         rest = end;
         continue;
      }
      if ((n == 2 && rest[0] == '.' && rest[1] == '.') || !strncmp(rest, "***", 3))
         return -ENOENT;
      if (n > NETISO_NAME_MAX || len + 1 + n > NETISO_PATH_MAX)
         return -ENAMETOOLONG;
      out[len++] = '/';
      memcpy(out + len, rest, n);
      len += n;
      rest = end;
   }
   if (!len)
      out[len++] = '/';
   out[len] = '\0';
   return 0;
}

/* ---- listings ---- */

static struct ns_listing *ns_listing_new(const char *path)
{
   struct ns_listing *l = (struct ns_listing*)calloc(1, sizeof(*l));
   if (l)
   {
      l->refs = 1;
      snprintf(l->path, sizeof(l->path), "%s", path);
   }
   return l;
}

static void ns_listing_clear(struct ns_listing *l)
{
   while (l->blocks)
   {
      struct ns_block *next = l->blocks->next;
      free(l->blocks);
      l->blocks = next;
   }
   free(l->ents);
   l->ents  = NULL;
   l->count = l->cap = 0;
   l->cut   = l->nomem = false;
}

static void ns_listing_release(struct ns_listing *l)
{
   if (!l || --l->refs > 0)
      return;
   ns_listing_clear(l);
   free(l);
}

static bool ns_listing_add(void *user, const struct netiso_entry *e)
{
   struct ns_listing *l = (struct ns_listing*)user;
   size_t len           = strlen(e->name);
   size_t need          = (offsetof(struct ns_ent, name) + len + 1 + 7) & ~(size_t)7;
   struct ns_ent *ent;
   /* Room for the entries a second way of listing gives again */
   if (l->count >= NS_DIR_LIMIT + NETISO_DIR_SERVER_MAX)
   {
      l->cut = true;
      return false;
   }
   if (l->count == l->cap)
   {
      unsigned cap         = l->cap ? l->cap * 2 : 256;
      struct ns_ent **ents = (struct ns_ent**)realloc(l->ents, cap * sizeof(*ents));
      if (!ents)
         goto nomem;
      l->ents = ents;
      l->cap  = cap;
   }
   if (!l->blocks || l->blocks->used + need > NS_BLOCK)
   {
      struct ns_block *b = (struct ns_block*)malloc(sizeof(*b) + NS_BLOCK);
      if (!b)
         goto nomem;
      b->next   = l->blocks;
      b->used   = 0;
      l->blocks = b;
   }
   ent = (struct ns_ent*)((char*)(l->blocks + 1) + l->blocks->used);
   l->blocks->used += need;
   ent->size  = e->size;
   ent->mtime = e->mtime;
   ent->dir   = e->dir;
   memcpy(ent->name, e->name, len + 1);
   l->ents[l->count++] = ent;
   return true;
nomem:
   l->nomem = true;
   return false;
}

static int ns_ent_cmp(const void *a, const void *b)
{
   return strcmp((*(struct ns_ent *const*)a)->name, (*(struct ns_ent *const*)b)->name);
}

static void ns_listing_sort(struct ns_listing *l)
{
   unsigned i, n = 0;
   if (l->count > 1)
      qsort(l->ents, l->count, sizeof(*l->ents), ns_ent_cmp);
   for (i = 0; i < l->count; i++)
      if (!n || strcmp(l->ents[n - 1]->name, l->ents[i]->name))
         l->ents[n++] = l->ents[i];
   l->count = n;
   if (l->count > NS_DIR_LIMIT)
   {
      l->count = NS_DIR_LIMIT;
      l->cut   = true;
   }
}

static const struct ns_ent *ns_listing_find(const struct ns_listing *l,
      const char *name)
{
   unsigned lo = 0, hi = l->count;
   while (lo < hi)
   {
      unsigned mid = lo + (hi - lo) / 2;
      int c        = strcmp(l->ents[mid]->name, name);
      if (!c)
         return l->ents[mid];
      if (c < 0)
         lo = mid + 1;
      else
         hi = mid;
   }
   return NULL;
}

static enum netiso_result ns_step_list(void *arg, int64_t deadline)
{
   struct ns_listing *l = (struct ns_listing*)arg;
   enum netiso_result r;
   ns_listing_clear(l);
   if ((r = netiso_open_dir(&ns_conn, l->path, deadline)) != NETISO_OK)
      return r;
   return netiso_read_dir(&ns_conn, deadline, ns_listing_add, l,
         &l->server_count);
}

/* The server's one-reply listing stops at 4,096 entries without saying
 * so. When it gave that many, the folder is read again entry by entry,
 * which has no such limit but stops at an entry the server cannot read,
 * and both results are joined. A failure here costs entries, not the
 * listing: the folder is then marked as cut. */
static void ns_list_more(struct ns_listing *l)
{
   int64_t until      = ns_port_now() + (int64_t)ns_cfg.timeout * 10;
   uint32_t got       = 0;
   bool whole         = false;
   if (     ns_connect(ns_port_now() + ns_cfg.timeout) == PS3_NET_SHARE_OK
         && netiso_open_dir(&ns_conn, l->path,
               ns_port_now() + ns_cfg.timeout) == NETISO_OK)
   {
      bool end = false;
      while (!end && ns_port_now() <= until && !l->nomem
            && l->count < NS_DIR_LIMIT + NETISO_DIR_SERVER_MAX)
         if (netiso_read_dir_entries(&ns_conn, ns_port_now() + ns_cfg.timeout,
                  NETISO_DIR_BATCH_MAX, ns_listing_add, l, &got, &end) != NETISO_OK)
            break;
      whole = end && got >= l->server_count;
   }
   if (!ns_conn.open)
      ns_active = NULL;
   if (!whole)
      l->cut = true;
}

/* Lists a folder, all of it, into a new listing */
static int ns_list(const char *path, struct ns_listing **out)
{
   struct ns_listing *l = ns_listing_new(path);
   enum ps3_net_share_error e;
   if (!l)
      return -ENOMEM;
   e = ns_run(ns_step_list, l);
   if (e == PS3_NET_SHARE_OK && !l->nomem
         && l->server_count >= NETISO_DIR_SERVER_MAX)
      ns_list_more(l);
   if (e != PS3_NET_SHARE_OK || l->nomem)
   {
      int err = l->nomem ? -ENOMEM : (e == PS3_NET_SHARE_NOT_FOUND ? -ENOENT : -EIO);
      ns_listing_release(l);
      return err;
   }
   ns_listing_sort(l);
   l->when = ns_port_now();
   if (l->cut)
      ns_say("%s: more entries than could be read, %u shown", l->path, l->count);
   /* The last listing answers the stat calls that follow it */
   ns_listing_release(ns_recent);
   ns_recent     = l;
   ns_recent_cut = l->cut;
   l->refs++;
   *out = l;
   return 0;
}

/* ---- stat ---- */

struct ns_stat_arg
{
   const char *path;
   struct netiso_stat st;
};

static enum netiso_result ns_step_stat(void *arg, int64_t deadline)
{
   struct ns_stat_arg *a = (struct ns_stat_arg*)arg;
   return netiso_stat(&ns_conn, a->path, deadline, &a->st);
}

/* From the last listing, while it is fresh: 1 found, 0 not there, -1 when
 * the listing cannot tell */
static int ns_stat_recent(const char *path, struct ns_info *info)
{
   const char *name = strrchr(path, '/');
   size_t parent    = (size_t)(name - path);
   const struct ns_ent *ent;
   if (     !ns_recent || !name[1]
         || ns_port_now() - ns_recent->when > NS_LISTING_AGE)
      return -1;
   /* The folder of "/a/b" is "/a", the folder of "/a" is "/" */
   if (parent == 0)
   {
      if (strcmp(ns_recent->path, "/"))
         return -1;
   }
   else if (strncmp(ns_recent->path, path, parent) || ns_recent->path[parent])
      return -1;
   if (!(ent = ns_listing_find(ns_recent, name + 1)))
      return ns_recent->cut ? -1 : 0;
   info->dir   = ent->dir;
   info->size  = ent->size;
   info->mtime = ent->mtime;
   return 1;
}

static int ns_stat_path(const char *path, struct ns_info *info)
{
   struct ns_stat_arg a;
   enum ps3_net_share_error e;
   int known = ns_stat_recent(path, info);
   if (known >= 0)
      return known ? 0 : -ENOENT;
   a.path = path;
   e      = ns_run(ns_step_stat, &a);
   if (e != PS3_NET_SHARE_OK)
      return e == PS3_NET_SHARE_NOT_FOUND ? -ENOENT : -EIO;
   info->dir   = a.st.dir;
   info->size  = a.st.size;
   info->mtime = a.st.mtime;
   return 0;
}

int ns_stat(const char *rest, struct ns_info *info)
{
   char path[NETISO_PATH_MAX + 1];
   int ret = ns_server_path(rest, path);
   if (ret < 0)
      return ret;
   ns_port_lock();
   ret = ns_stat_path(path, info);
   ns_port_unlock();
   return ret;
}

/* ---- files ---- */

struct ns_read_arg
{
   struct ns_file *f;
   uint64_t offset;
   void *buf;
   uint32_t len;
   bool changed;
};

/* Makes the file the server's active one. With f->size below zero the
 * file is being opened and takes the size and date the server gives;
 * later they must still be the same. */
static enum netiso_result ns_activate(struct ns_file *f, int64_t deadline,
      bool *changed)
{
   int64_t size;
   uint64_t mtime;
   enum netiso_result r;
   if (ns_active == f && ns_conn.open)
      return NETISO_OK;
   ns_active = NULL;
   r = netiso_open_file(&ns_conn, f->path, deadline, &size, &mtime);
   if (r == NETISO_NO && f->size >= 0)
      *changed = true;
   if (r != NETISO_OK)
      return r;
   if (f->size < 0)
   {
      f->size  = size;
      f->mtime = mtime;
   }
   else if (size != f->size || mtime != f->mtime)
   {
      *changed = true;
      return NETISO_NO;
   }
   ns_active = f;
   return NETISO_OK;
}

static enum netiso_result ns_step_open(void *arg, int64_t deadline)
{
   bool changed;
   return ns_activate((struct ns_file*)arg, deadline, &changed);
}

static enum netiso_result ns_step_read(void *arg, int64_t deadline)
{
   struct ns_read_arg *a = (struct ns_read_arg*)arg;
   uint32_t got          = 0;
   enum netiso_result r  = ns_activate(a->f, deadline, &a->changed);
   if (r != NETISO_OK)
      return r;
   r = netiso_read_file(&ns_conn, a->offset, a->buf, a->len, deadline, &got);
   /* The read never reaches past the size the file had when opened, so
    * fewer bytes, or the server's own "failed", mean the file is not what
    * it was. The connection is closed: its state is not known. */
   if (r == NETISO_NO || (r == NETISO_OK && got != a->len))
   {
      ns_drop();
      return NETISO_BAD_REPLY;
   }
   return r;
}

static void ns_wins_forget(struct ns_file *f);

/* Reads len bytes at offset, len within the file and at most NS_CHUNK */
static int ns_read_chunk(struct ns_file *f, uint64_t offset, void *buf,
      uint32_t len)
{
   struct ns_read_arg a;
   enum ps3_net_share_error e;
   if (f->dead)
      return -EIO;
   a.f       = f;
   a.offset  = offset;
   a.buf     = buf;
   a.len     = len;
   a.changed = false;
   e         = ns_run(ns_step_read, &a);
   if (a.changed)
   {
      ns_port_mem_lock();
      f->dead = true;
      ns_wins_forget(f);
      ns_port_mem_unlock();
      ns_say("%s changed on the server while open", f->path);
   }
   return e == PS3_NET_SHARE_OK ? 0 : -EIO;
}

static struct ns_file *ns_file_of(int slot)
{
   return (slot >= 0 && slot < NS_FILES && ns_files[slot].used)
      ? &ns_files[slot] : NULL;
}

/* ---- windows ---- */

static struct ns_win *ns_win_find(const struct ns_file *f, int64_t at)
{
   int i;
   for (i = 0; i < NS_WINDOWS; i++)
      if (ns_wins[i].f == f && at >= ns_wins[i].at && at < ns_wins[i].at + NS_WINDOW)
         return &ns_wins[i];
   return NULL;
}

/* The length of piece n of a window */
static uint32_t ns_win_piece_len(const struct ns_win *w, unsigned n)
{
   int64_t start = w->at + (int64_t)n * NS_CHUNK;
   int64_t left  = w->f->size - start;
   return left >= NS_CHUNK ? NS_CHUNK : (left > 0 ? (uint32_t)left : 0);
}

/* Copies what the windows hold of len bytes of f at at, from at on without
 * a gap: the bytes copied. Under the second lock. */
static size_t ns_win_copy(struct ns_file *f, int64_t at, void *buf, size_t len)
{
   size_t done = 0;
   while (done < len)
   {
      int64_t from     = at + (int64_t)done;
      struct ns_win *w = ns_win_find(f, from);
      unsigned k;
      size_t n;
      if (!w)
         break;
      k = (unsigned)((from - w->at) / NS_CHUNK);
      if (!(w->have & (1u << k)))
         break;
      n = (size_t)(w->at + (int64_t)k * NS_CHUNK + ns_win_piece_len(w, k) - from);
      if (n > len - done)
         n = len - done;
      memcpy((char*)buf + done, w->data + (from - w->at), n);
      w->used = ns_port_now();
      done   += n;
   }
   return done;
}

/* A file that is being read on, short read after short read */
static bool ns_file_streams(const struct ns_file *f, int64_t now)
{
   return f->used && !f->dead && !f->data && f->ahead
      && now - f->read_at <= NS_FILE_IDLE;
}

/* How many windows a file may keep from its position on: all of them but
 * one when it is the only file being read on, an even part otherwise.
 * Under the second lock. */
static int ns_win_share(int64_t now)
{
   int i, n = 0;
   for (i = 0; i < NS_FILES; i++)
      if (ns_file_streams(&ns_files[i], now))
         n++;
   return n > 1 ? (NS_WINDOWS / n ? NS_WINDOWS / n : 1) : NS_WINDOWS - 1;
}

/* A window for the stretch of f that holds at, when f has none: the one
 * that is missed least. In this order: a free one; one of another file
 * that is no longer read; one that lies behind its file's position, or
 * far from it; one that its file holds beyond its share. The thread that
 * reads ahead takes no other. A reader, which must have a window, then
 * takes one that lies ahead of its file's position, and last one in which
 * another file is being read. NULL when there is no memory for it. Under
 * both locks. */
static struct ns_win *ns_win_take(struct ns_file *f, int64_t at, bool ahead)
{
   struct ns_win *w = NULL;
   int64_t now      = ns_port_now();
   int share        = ns_win_share(now);
   int best         = 0, i;
   for (i = 0; i < NS_WINDOWS; i++)
   {
      struct ns_win *c = &ns_wins[i];
      int score;
      if (!c->f)
         score = 1;
      else
      {
         const struct ns_file *g = c->f;
         /* Of f, the position is the one the reader is at now */
         int64_t pos = (g == f && !ahead) ? at
            : (g->last_at > 0 ? g->last_at - 1 : 0);
         int64_t rel = c->at / NS_WINDOW - pos / NS_WINDOW;
         if (g != f && now - g->read_at > NS_FILE_IDLE)
            score = 2;
         else if (rel < 0 || rel >= NS_WINDOWS)
            score = 3;
         else if (rel > 0 && rel >= share)
            score = 4;
         else if (ahead)
            continue;
         else
            score = rel > 0 ? 5 : 6;
      }
      if (!w || score < best || (score == best && c->used < w->used))
      {
         w    = c;
         best = score;
      }
   }
   if (!w || (!w->data && !(w->data = (uint8_t*)malloc(NS_WINDOW))))
      return NULL;
   w->f    = f;
   w->at   = at - at % NS_WINDOW;
   w->have = 0;
   w->used = now;
   return w;
}

/* The windows of a file are no longer its own. Under both locks. */
static void ns_wins_forget(struct ns_file *f)
{
   int i;
   for (i = 0; i < NS_WINDOWS; i++)
      if (ns_wins[i].f == f)
      {
         ns_wins[i].f    = NULL;
         ns_wins[i].have = 0;
      }
}

/* Under both locks */
static void ns_wins_free(void)
{
   int i;
   for (i = 0; i < NS_WINDOWS; i++)
   {
      free(ns_wins[i].data);
      memset(&ns_wins[i], 0, sizeof(ns_wins[i]));
   }
}

/* Reads the piece of f that holds at into a window, for a reader or for
 * the thread: 0, -EIO, or -ENOMEM when no window is to be had. Under the
 * first lock, which keeps the window from being given away meanwhile. */
static int ns_win_fetch(struct ns_file *f, int64_t at, bool ahead)
{
   struct ns_win *w;
   unsigned k;
   int err;
   ns_port_mem_lock();
   if (!(w = ns_win_find(f, at)))
      w = ns_win_take(f, at, ahead);
   ns_port_mem_unlock();
   if (!w)
      return -ENOMEM;
   k = (unsigned)((at - w->at) / NS_CHUNK);
   if (w->have & (1u << k))
      return 0;
   /* Into a piece that no reader looks at before its bit is set */
   err = ns_read_chunk(f, (uint64_t)(w->at + (int64_t)k * NS_CHUNK),
         w->data + (size_t)k * NS_CHUNK, ns_win_piece_len(w, k));
   ns_port_mem_lock();
   if (!err && w->f == f)
   {
      w->have |= 1u << k;
      if (ahead)
         ns_count.ahead++;
      else
         ns_count.waited++;
   }
   ns_port_mem_unlock();
   return err;
}

/* ---- reading ahead ---- */

/* What to fetch next: of the files that are read on, the missing piece
 * nearest to its file's position, within NS_AHEAD of it and within the
 * file's share of the windows. Under the second lock. */
static bool ns_ahead_next(int *slot, int64_t *at, int64_t now)
{
   int share       = ns_win_share(now);
   int64_t nearest = 0;
   bool found      = false;
   int i;
   for (i = 0; i < NS_FILES; i++)
   {
      struct ns_file *f = &ns_files[i];
      int64_t pos, p, end;
      if (!ns_file_streams(f, now))
         continue;
      pos = f->last_at > 0 ? f->last_at - 1 : 0;
      end = pos + NS_AHEAD;
      if (end > f->size)
         end = f->size;
      for (p = pos - pos % NS_CHUNK; p < end; p += NS_CHUNK)
      {
         const struct ns_win *w = ns_win_find(f, p);
         if (p / NS_WINDOW - pos / NS_WINDOW >= share)
            break;
         if (w && (w->have & (1u << ((p - w->at) / NS_CHUNK))))
            continue;
         if (!found || p - pos < nearest)
         {
            found   = true;
            nearest = p - pos;
            *slot   = i;
            *at     = p;
         }
         break;
      }
   }
   return found;
}

static void ns_ahead_thread(void)
{
   int64_t idle_since = 0, retry = 0;
   for (;;)
   {
      int64_t now = ns_port_now(), at = 0;
      int slot    = 0;
      bool work, busy = false;
      int i;
      ns_port_mem_lock();
      work = !ns_ahead_stop && ns_ahead_next(&slot, &at, now);
      for (i = 0; i < NS_FILES && !busy; i++)
         busy = ns_file_streams(&ns_files[i], now);
      if (busy)
         idle_since = 0;
      else if (!idle_since)
         idle_since = now;
      /* Nothing is read on any more: the thread ends, and the next file
       * that needs it starts another */
      if (ns_ahead_stop || (!busy && now - idle_since > NS_FILE_IDLE))
      {
         ns_ahead_running = false;
         ns_port_mem_unlock();
         return;
      }
      ns_port_mem_unlock();
      /* A reader that waits for the first lock goes first */
      if (!work || now < retry || ns_port_contended())
      {
         ns_port_sleep(work && now >= retry ? 1 : 5);
         continue;
      }
      ns_port_lock();
      if (!ns_ahead_stop && ns_file_of(slot) && !ns_files[slot].dead
            && !ns_files[slot].data && at < ns_files[slot].size)
      {
         /* While the server is away it is asked every two seconds, not
          * after the usual pause, and not at once again */
         if (ns_retry_at > now + 2000)
            ns_retry_at = now + 2000;
         if (ns_win_fetch(&ns_files[slot], at, true))
            retry = ns_port_now() + (ns_outage ? 2000 : 500);
      }
      ns_port_unlock();
      if (ns_port_contended())
         ns_port_sleep(1);
   }
}

/* A short read of len bytes at pos was asked of f. Under the second lock. */
static void ns_read_note(struct ns_file *f, int64_t pos, size_t len)
{
   /* Reads that follow one another, give or take a piece: a disc image
    * being played. Reads all over the file are not read ahead of. */
   f->ahead   = f->last_at >= 0 && pos >= f->last_at - NS_CHUNK
      && pos <= f->last_at + NS_CHUNK;
   f->last_at = pos + (int64_t)len;
   f->read_at = ns_port_now();
   if (f->ahead && !ns_ahead_running && !ns_ahead_stop)
   {
      ns_ahead_running = ns_port_thread(ns_ahead_thread);
      if (ns_ahead_running)
         ns_count.threads++;
   }
}

/* After a read of slot's file failed with err, for its caller, which
 * holds the first lock once. When the server cannot be reached, waits a
 * moment with the lock given up and returns 0: the caller then looks
 * everything up again and repeats the read. That goes on for the time of
 * ns_patience_ms from the first failure (*until, 0 before it); then, and
 * when the file itself is no good, the error comes back. */
static int ns_patience(int slot, struct ns_file *f, int err, int64_t *until)
{
   int64_t now = ns_port_now();
   /* Only for a server that is away: a file that changed, or an answer
    * that makes no sense, will not get better */
   if (     f->dead || ns_outage || !ns_patience_ms
         || (     ns_last_error != PS3_NET_SHARE_UNREACHABLE
               && ns_last_error != PS3_NET_SHARE_REFUSED
               && ns_last_error != PS3_NET_SHARE_LOST
               && ns_last_error != PS3_NET_SHARE_NO_NETWORK))
      return err;
   if (!*until)
   {
      *until = now + ns_patience_ms;
      ns_say("%s:%u: waiting for the server", ns_cfg.host, ns_cfg.port);
   }
   if (now >= *until)
   {
      ns_outage_set(true);
      ns_say("%s:%u: gave up waiting for the server", ns_cfg.host, ns_cfg.port);
      return err;
   }
   ns_port_unlock();
   ns_port_sleep(250);
   ns_port_lock();
   if (ns_file_of(slot) != f)
      return -EBADF;
   /* Asked again once a second, not after the usual pause */
   now = ns_port_now();
   if (ns_retry_at > now + 1000)
      ns_retry_at = now + 1000;
   return 0;
}

bool ns_file_valid(int slot)
{
   return ns_file_of(slot) != NULL;
}

size_t ps3_net_share_memory(void);

static void ns_file_free(struct ns_file *f)
{
   int i;
   if (ns_active == f)
      ns_active = NULL;
   if (f->data)
      ns_small_bytes -= (size_t)f->size;
   /* For the log: how a file that was read in short pieces was served.
    * The numbers are those of all files since the library started. */
   if (f->last_at >= 0 && f->path && !f->data)
   {
      size_t held = ps3_net_share_memory();
      struct ns_counts c;
      ns_counts_get(&c, false);
      ns_say("%s closed. Short reads so far: %lu from memory, %lu pieces "
            "read ahead, %lu waited for, the longest read %lu ms; %u KiB held",
            f->path, c.from_mem, c.ahead, c.waited, c.longest,
            (unsigned)(held / 1024));
   }
   ns_port_mem_lock();
   ns_wins_forget(f);
   free(f->data);
   free(f->path);
   memset(f, 0, sizeof(*f));
   /* The windows go with the last file */
   for (i = 0; i < NS_FILES && !ns_files[i].used; i++);
   if (i == NS_FILES)
      ns_wins_free();
   ns_port_mem_unlock();
}

int ns_file_open(const char *rest)
{
   char path[NETISO_PATH_MAX + 1];
   struct ns_info info;
   struct ns_file *f;
   enum ps3_net_share_error e;
   uint8_t *data;
   char *dup;
   int slot, ret;

   if ((ret = ns_server_path(rest, path)) < 0)
      return ret;
   ns_port_lock();
   for (slot = 0; slot < NS_FILES && ns_files[slot].used; slot++);
   if (slot == NS_FILES)
   {
      ret = -EMFILE;
      goto out;
   }
   /* Asked first: the server drops a client whose open fails, and opens
    * a folder as if it were a file */
   if ((ret = ns_stat_path(path, &info)) < 0)
      goto out;
   if (info.dir)
   {
      ret = -EISDIR;
      goto out;
   }
   f = &ns_files[slot];
   if (!(dup = strdup(path)))
   {
      ret = -ENOMEM;
      goto out;
   }
   ns_port_mem_lock();
   memset(f, 0, sizeof(*f));
   f->path    = dup;
   f->used    = true;
   f->size    = -1;
   f->last_at = -1;
   ns_port_mem_unlock();
   e          = ns_run(ns_step_open, f);
   if (e != PS3_NET_SHARE_OK)
   {
      ret = (e == PS3_NET_SHARE_NOT_FOUND) ? -ENOENT : -EIO;
      ns_file_free(f);
      goto out;
   }
   if (     f->size > 0 && f->size <= NS_SMALL_FILE
         && ns_small_bytes + (size_t)f->size <= NS_SMALL_TOTAL
         && (data = (uint8_t*)malloc((size_t)f->size)))
   {
      int64_t at;
      for (at = 0; at < f->size; at += NS_CHUNK)
      {
         uint32_t n = (uint32_t)(f->size - at > NS_CHUNK ? NS_CHUNK : f->size - at);
         if ((ret = ns_read_chunk(f, (uint64_t)at, data + at, n)) < 0)
         {
            free(data);
            ns_file_free(f);
            goto out;
         }
      }
      ns_small_bytes += (size_t)f->size;
      ns_port_mem_lock();
      f->data = data;
      ns_port_mem_unlock();
   }
   ret = slot;
out:
   ns_port_unlock();
   return ret;
}

int ns_file_close(int slot)
{
   struct ns_file *f;
   ns_port_lock();
   if ((f = ns_file_of(slot)))
      ns_file_free(f);
   ns_port_unlock();
   return f ? 0 : -EBADF;
}

long ns_file_read(int slot, void *buf, size_t len)
{
   struct ns_file *f;
   int64_t pos, left, until = 0, began = 0;
   size_t done = 0;
   bool brief  = false;

   /* What is in memory is given out under the second lock alone: the
    * first one may be held for a request by the thread that reads ahead */
   ns_port_mem_lock();
   if (!(f = ns_file_of(slot)))
   {
      ns_port_mem_unlock();
      return -EBADF;
   }
   pos  = f->pos;
   left = f->size - pos;
   if (f->dead)
   {
      ns_port_mem_unlock();
      return -EIO;
   }
   if (left <= 0 || !len)
      len = 0;
   else
   {
      if ((int64_t)len > left)
         len = (size_t)left;
      /* A caller's long is 32 bits on the console */
      if (len > 0x40000000)
         len = 0x40000000;
      if (f->data)
      {
         memcpy(buf, f->data + pos, len);
         done = len;
      }
      else if (len <= NS_CHUNK)
      {
         /* A short read is answered from a window, which is filled a
          * piece of NS_CHUNK bytes at a time: the server sends a reply's
          * length and data apart, so each request for less than a network
          * packet can wait tens of milliseconds for an acknowledgement,
          * and a disc image is read 2 KiB at a time. Up to a whole piece
          * counts as short: newlib's stdio reads a file in pieces of the
          * block size the share gives for it, which is NS_CHUNK. */
         brief = true;
         began = ns_port_now();
         ns_read_note(f, pos, len);
         done  = ns_win_copy(f, pos, buf, len);
         if (done == len)
            ns_count.from_mem++;
      }
   }
   if (done == len)
      f->pos = pos + (int64_t)done;
   ns_port_mem_unlock();

   /* The first lock is taken for one request at a time: a folder being
    * scanned never holds up a game for longer than that */
   while (done < len)
   {
      int64_t at = pos + (int64_t)done;
      size_t n   = NS_CHUNK;
      int err    = 0;
      /* The server is away and was waited for: the thread goes on asking
       * for what was wanted here, this read does not wait again */
      if (ns_outage)
         return -EIO;
      ns_port_lock();
      if (ns_file_of(slot) != f)
         err = -EBADF;
      else if (f->dead)
         err = -EIO;
      else if (!brief)
      {
         /* A long read: request after request of NS_CHUNK bytes, and one
          * for what is left */
         if (n > len - done)
            n = len - done;
         err = ns_read_chunk(f, (uint64_t)at, (char*)buf + done, (uint32_t)n);
      }
      else
      {
         /* The thread may have fetched it while this one waited */
         ns_port_mem_lock();
         n = ns_win_copy(f, at, (char*)buf + done, len - done);
         ns_port_mem_unlock();
         if (!n && !(err = ns_win_fetch(f, at, false)))
         {
            ns_port_mem_lock();
            n = ns_win_copy(f, at, (char*)buf + done, len - done);
            ns_port_mem_unlock();
         }
         if (err == -ENOMEM)
         {
            /* No memory for a window: the bytes asked for, no more */
            n   = len - done;
            err = ns_read_chunk(f, (uint64_t)at, (char*)buf + done, (uint32_t)n);
         }
      }
      if (err == -EIO && !(err = ns_patience(slot, f, err, &until)))
      {
         ns_port_unlock();
         continue;
      }
      ns_port_unlock();
      /* Nothing of a read that failed half way is given out: a short
       * count would look like the end of the file */
      if (err < 0)
         return err;
      until = 0;
      done += n;
      if (done < len && ns_port_contended())
         ns_port_sleep(1);
   }
   ns_port_mem_lock();
   if (ns_file_of(slot) == f && f->pos == pos)
      f->pos = pos + (int64_t)done;
   if (brief)
   {
      unsigned long took = (unsigned long)(ns_port_now() - began);
      if (took > ns_count.longest)
         ns_count.longest = took;
   }
   ns_port_mem_unlock();
   return (long)done;
}

int64_t ns_file_seek(int slot, int64_t pos, int whence)
{
   struct ns_file *f;
   int64_t at = -EBADF;
   ns_port_mem_lock();
   if ((f = ns_file_of(slot)))
   {
      switch (whence)
      {
         case SEEK_SET: at = pos;           break;
         case SEEK_CUR: at = f->pos + pos;  break;
         case SEEK_END: at = f->size + pos; break;
         default:       at = -1;            break;
      }
      if (at < 0)
         at = -EINVAL;
      else
         f->pos = at;
   }
   ns_port_mem_unlock();
   return at;
}

int ns_file_info(int slot, struct ns_info *info)
{
   struct ns_file *f;
   int ret = -EBADF;
   ns_port_mem_lock();
   if ((f = ns_file_of(slot)))
   {
      info->dir   = false;
      info->size  = f->size;
      info->mtime = f->mtime;
      ret         = f->dead ? -EIO : 0;
   }
   ns_port_mem_unlock();
   return ret;
}

/* ---- folders ---- */

static struct ns_dir *ns_dir_of(int slot)
{
   return (slot >= 0 && slot < NS_DIRS && ns_dirs[slot].used)
      ? &ns_dirs[slot] : NULL;
}

bool ns_dir_valid(int slot)
{
   return ns_dir_of(slot) != NULL;
}

int ns_dir_open(const char *rest)
{
   char path[NETISO_PATH_MAX + 1];
   int slot, ret;
   if ((ret = ns_server_path(rest, path)) < 0)
      return ret;
   ns_port_lock();
   for (slot = 0; slot < NS_DIRS && ns_dirs[slot].used; slot++);
   if (slot == NS_DIRS)
      ret = -EMFILE;
   else if ((ret = ns_list(path, &ns_dirs[slot].list)) == 0)
   {
      ns_dirs[slot].used = true;
      ns_dirs[slot].pos  = 0;
      ret                = slot;
   }
   ns_port_unlock();
   return ret;
}

int ns_dir_next(int slot, char *name, size_t len, struct ns_info *info)
{
   struct ns_dir *d;
   int ret = 0;
   ns_port_lock();
   if ((d = ns_dir_of(slot)) && d->pos < d->list->count)
   {
      const struct ns_ent *ent = d->list->ents[d->pos++];
      snprintf(name, len, "%s", ent->name);
      info->dir   = ent->dir;
      info->size  = ent->size;
      info->mtime = ent->mtime;
      ret         = 1;
   }
   ns_port_unlock();
   return ret;
}

void ns_dir_rewind(int slot)
{
   ns_dir_seek(slot, 0);
}

long ns_dir_tell(int slot)
{
   struct ns_dir *d;
   long pos = -1;
   ns_port_lock();
   if ((d = ns_dir_of(slot)))
      pos = (long)d->pos;
   ns_port_unlock();
   return pos;
}

void ns_dir_seek(int slot, long pos)
{
   struct ns_dir *d;
   ns_port_lock();
   if ((d = ns_dir_of(slot)) && pos >= 0)
      d->pos = (unsigned long)pos > d->list->count ? d->list->count : (unsigned)pos;
   ns_port_unlock();
}

int ns_dir_close(int slot)
{
   struct ns_dir *d;
   ns_port_lock();
   if ((d = ns_dir_of(slot)))
   {
      ns_listing_release(d->list);
      memset(d, 0, sizeof(*d));
   }
   ns_port_unlock();
   return d ? 0 : -EBADF;
}

/* ---- the server ---- */

bool ps3_net_share_address_ok(const char *host)
{
   size_t i;
   if (!host || !*host || host[0] == '-' || host[0] == '.')
      return false;
   for (i = 0; host[i]; i++)
   {
      char c = host[i];
      if (     !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z')
            && !(c >= '0' && c <= '9') && c != '.' && c != '-')
         return false;
   }
   return i < sizeof(ns_cfg.host);
}

void ns_configure(const char *host, unsigned port, unsigned timeout)
{
   bool set = ps3_net_share_address_ok(host);
   int i;
   if (!port || port > 65535)
      port = PS3_NET_SHARE_PORT;
   if (!timeout)
      timeout = PS3_NET_SHARE_TIMEOUT;
   if (timeout < PS3_NET_SHARE_TIMEOUT_MIN)
      timeout = PS3_NET_SHARE_TIMEOUT_MIN;
   if (timeout > PS3_NET_SHARE_TIMEOUT_MAX)
      timeout = PS3_NET_SHARE_TIMEOUT_MAX;
   ns_port_lock();
   if (     set != ns_cfg.set || port != ns_cfg.port
         || (set && strcmp(host, ns_cfg.host)))
   {
      /* Another server: nothing of the old one is good any more */
      ns_drop();
      ns_port_mem_lock();
      for (i = 0; i < NS_FILES; i++)
         if (ns_files[i].used)
         {
            ns_files[i].dead = true;
            ns_wins_forget(&ns_files[i]);
         }
      ns_port_mem_unlock();
      ns_outage_set(false);
      ns_listing_release(ns_recent);
      ns_recent   = NULL;
      ns_retry_at = 0;
      ns_cfg.set  = set;
      ns_cfg.port = port;
      snprintf(ns_cfg.host, sizeof(ns_cfg.host), "%s", set ? host : "");
   }
   ns_cfg.timeout = timeout * 1000;
   ns_port_unlock();
}

bool ps3_net_share_enabled(void)
{
   return ns_cfg.set;
}

bool ps3_net_share_handles(const char *path)
{
   return ns_rest(path) != NULL;
}

void ps3_net_share_close(void)
{
   int i;
   /* The thread that reads ahead ends first: nothing of the library runs
    * when the program is replaced by another. The next read that needs
    * the thread starts it again. */
   ns_port_mem_lock();
   ns_ahead_stop = true;
   ns_port_mem_unlock();
   ns_port_lock();
   ns_drop();
   ns_port_unlock();
   for (i = 0; i < 2000; i++)
   {
      bool running;
      ns_port_mem_lock();
      running = ns_ahead_running;
      if (!running)
         ns_ahead_stop = false;
      ns_port_mem_unlock();
      if (!running)
         return;
      ns_port_sleep(1);
   }
}

void ps3_net_share_wake(void)
{
   ns_port_lock();
   ns_retry_at = 0;
   ns_outage_set(false);
   ns_port_unlock();
}

size_t ps3_net_share_memory(void)
{
   const struct ns_listing *seen[NS_DIRS + 1];
   size_t total = 0;
   int i, j, n  = 0;
   ns_port_lock();
   ns_port_mem_lock();
   total += ns_small_bytes;
   for (i = 0; i < NS_WINDOWS; i++)
      if (ns_wins[i].data)
         total += NS_WINDOW;
   for (i = 0; i < NS_FILES; i++)
      if (ns_files[i].used && ns_files[i].path)
         total += strlen(ns_files[i].path) + 1;
   ns_port_mem_unlock();
   for (i = -1; i < NS_DIRS; i++)
   {
      const struct ns_listing *l = i < 0 ? ns_recent
         : (ns_dirs[i].used ? ns_dirs[i].list : NULL);
      const struct ns_block *b;
      for (j = 0; j < n && seen[j] != l; j++);
      if (!l || j < n)
         continue;
      seen[n++] = l;
      total    += sizeof(*l) + l->cap * sizeof(*l->ents);
      for (b = l->blocks; b; b = b->next)
         total += sizeof(*b) + NS_BLOCK;
   }
   ns_port_unlock();
   return total;
}

unsigned long ps3_net_share_errors(void)
{
   return ns_error_count;
}

enum ps3_net_share_error ps3_net_share_last_error(void)
{
   return ns_last_error;
}

unsigned long ps3_net_share_error_age(void)
{
   int64_t age;
   ns_port_lock();
   age = ns_error_count ? ns_port_now() - ns_error_at : -1;
   ns_port_unlock();
   return (age < 0 || age > 0x7FFFFFFF) ? 0x7FFFFFFFul : (unsigned long)age;
}

bool ps3_net_share_listing_cut(void)
{
   return ns_recent_cut;
}

void ps3_net_share_set_network_init(int (*init)(void))
{
   ns_port_network_init = init;
}

void ps3_net_share_probe(struct ps3_net_share_probe *out)
{
   struct ns_listing *l = NULL;
   unsigned i;
   memset(out, 0, sizeof(*out));
   ns_port_lock();
   if (!ns_cfg.set)
      out->error = PS3_NET_SHARE_NOT_SET;
   else
   {
      unsigned long before = ns_error_count;
      ns_retry_at          = 0;
      if (ns_list("/", &l) < 0)
         out->error = ns_error_count != before ? ns_last_error
            : PS3_NET_SHARE_NOT_FOUND;
   }
   if (l)
   {
      out->entries = l->count;
      for (i = 0; i < l->count; i++)
      {
         const struct ns_ent *ent = l->ents[i];
         char *to = !strcasecmp(ent->name, "ROMS") ? out->roms
            : !strcasecmp(ent->name, "PSXISO") ? out->psxiso : NULL;
         /* The spelling in capitals wins when the share has several */
         if (to && ent->dir && (!*to || !strcmp(ent->name, "ROMS")
                  || !strcmp(ent->name, "PSXISO")))
            snprintf(to, sizeof(out->roms), "%s", ent->name);
      }
      ns_listing_release(l);
   }
   ns_port_unlock();
}
