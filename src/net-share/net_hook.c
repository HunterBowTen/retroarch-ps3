/* Games from a PS3 Net Server share: the file calls that reach it.
 *
 * PSL1GHT's newlib sends every file call through the table __syscalls.
 * This file puts its own entries there, as the NTFS and exFAT drives'
 * library does: a path below /ps3net:/, or a file or folder opened there,
 * is served by net_share.c; everything else goes to the entry that was in
 * the table before, which is the system's or that library's. The two can
 * be installed in either order.
 *
 * Nothing is written to the share: writes, new files and renames fail
 * with EROFS.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <sys/syscalls.h>

#include "ps3_net_share.h"
#include "net_share.h"

/* Descriptors of files and folders open on the share: far above the
 * system's own, and beside the USB drives' 0x5A00 and 0x5B00 */
#define NS_FD_BASE   0x5C00
#define NS_DIR_BASE  0x5D00
/* sysFs's "no such file" */
#define NS_FS_ENOENT ((s32)0x80010006)

static struct __syscalls_t ns_orig;
static bool ns_hooked;

#define NS_PASS(call, ...) \
   (ns_orig.call ? ns_orig.call(__VA_ARGS__) : (r->_errno = ENOSYS, -1))

static bool ns_fd_file(int fd, int *slot)
{
   *slot = fd - NS_FD_BASE;
   return fd >= NS_FD_BASE && ns_file_valid(*slot);
}

static bool ns_fd_dir(int fd, int *slot)
{
   *slot = fd - NS_DIR_BASE;
   return fd >= NS_DIR_BASE && ns_dir_valid(*slot);
}

static void ns_fill_stat(struct stat *st, const struct ns_info *info)
{
   memset(st, 0, sizeof(*st));
   st->st_mode    = info->dir ? (S_IFDIR | 0555) : (S_IFREG | 0444);
   st->st_nlink   = 1;
   st->st_size    = (off_t)info->size;
   st->st_atime   = (time_t)info->mtime;
   st->st_mtime   = (time_t)info->mtime;
   st->st_ctime   = (time_t)info->mtime;
   st->st_blksize = NS_CHUNK;
   st->st_blocks  = (info->size + 511) / 512;
}

/* ---- newlib's calls ---- */

static int ns_open_r(struct _reent *r, const char *path, int flags, int mode)
{
   const char *rest = ns_rest(path);
   int slot;
   if (!rest)
      return NS_PASS(open_r, r, path, flags, mode);
   if (     (flags & O_ACCMODE) != O_RDONLY
         || (flags & (O_CREAT | O_TRUNC | O_APPEND)))
   {
      r->_errno = EROFS;
      return -1;
   }
   if ((slot = ns_file_open(rest)) < 0)
   {
      r->_errno = -slot;
      return -1;
   }
   return NS_FD_BASE + slot;
}

static int ns_close_r(struct _reent *r, int fd)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(close_r, r, fd);
   ns_file_close(slot);
   return 0;
}

static _ssize_t ns_read_r(struct _reent *r, int fd, void *ptr, size_t len)
{
   int slot;
   long got;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(read_r, r, fd, ptr, len);
   if ((got = ns_file_read(slot, ptr, len)) < 0)
   {
      r->_errno = (int)-got;
      return -1;
   }
   return (_ssize_t)got;
}

static _ssize_t ns_write_r(struct _reent *r, int fd, const void *ptr,
      size_t len)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(write_r, r, fd, ptr, len);
   r->_errno = EBADF;
   return -1;
}

static _off_t ns_lseek_r(struct _reent *r, int fd, _off_t pos, int dir)
{
   int slot;
   int64_t at;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(lseek_r, r, fd, pos, dir);
   if ((at = ns_file_seek(slot, (int64_t)pos, dir)) < 0)
   {
      r->_errno = (int)-at;
      return -1;
   }
   /* A position this call's type cannot hold */
   if ((int64_t)(_off_t)at != at)
   {
      r->_errno = EOVERFLOW;
      return -1;
   }
   return (_off_t)at;
}

static _off64_t ns_lseek64_r(struct _reent *r, int fd, _off64_t pos, int dir)
{
   int slot;
   int64_t at;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(lseek64_r, r, fd, pos, dir);
   if ((at = ns_file_seek(slot, (int64_t)pos, dir)) < 0)
   {
      r->_errno = (int)-at;
      return -1;
   }
   return (_off64_t)at;
}

static int ns_fstat_slot(struct _reent *r, int slot, struct stat *st)
{
   struct ns_info info;
   int ret = ns_file_info(slot, &info);
   if (ret < 0)
   {
      r->_errno = -ret;
      return -1;
   }
   ns_fill_stat(st, &info);
   return 0;
}

static int ns_fstat_r(struct _reent *r, int fd, struct stat *st)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(fstat_r, r, fd, st);
   return ns_fstat_slot(r, slot, st);
}

static int ns_fstat64_r(struct _reent *r, int fd, struct stat *st)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(fstat64_r, r, fd, st);
   return ns_fstat_slot(r, slot, st);
}

static int ns_stat_rest(struct _reent *r, const char *rest, struct stat *st)
{
   struct ns_info info;
   int ret = ns_stat(rest, &info);
   if (ret < 0)
   {
      r->_errno = -ret;
      return -1;
   }
   ns_fill_stat(st, &info);
   return 0;
}

static int ns_stat_r(struct _reent *r, const char *path, struct stat *st)
{
   const char *rest = ns_rest(path);
   if (!rest)
      return NS_PASS(stat_r, r, path, st);
   return ns_stat_rest(r, rest, st);
}

static int ns_stat64_r(struct _reent *r, const char *path, struct stat *st)
{
   const char *rest = ns_rest(path);
   if (!rest)
      return NS_PASS(stat64_r, r, path, st);
   return ns_stat_rest(r, rest, st);
}

static int ns_ftruncate_r(struct _reent *r, int fd, off_t len)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(ftruncate_r, r, fd, len);
   r->_errno = EBADF;
   return -1;
}

static int ns_fsync_r(struct _reent *r, int fd)
{
   int slot;
   if (!ns_fd_file(fd, &slot))
      return NS_PASS(fsync_r, r, fd);
   return 0;
}

/* The calls that would change the share */
#define NS_READ_ONLY(test) \
   if (test) { r->_errno = EROFS; return -1; }

static int ns_truncate_r(struct _reent *r, const char *path, off_t len)
{
   NS_READ_ONLY(ns_rest(path));
   return NS_PASS(truncate_r, r, path, len);
}

static int ns_link_r(struct _reent *r, const char *old, const char *new_)
{
   NS_READ_ONLY(ns_rest(old) || ns_rest(new_));
   return NS_PASS(link_r, r, old, new_);
}

static int ns_unlink_r(struct _reent *r, const char *name)
{
   NS_READ_ONLY(ns_rest(name));
   return NS_PASS(unlink_r, r, name);
}

static int ns_chmod_r(struct _reent *r, const char *path, mode_t mode)
{
   NS_READ_ONLY(ns_rest(path));
   return NS_PASS(chmod_r, r, path, mode);
}

static int ns_rename_r(struct _reent *r, const char *old, const char *new_)
{
   NS_READ_ONLY(ns_rest(old) || ns_rest(new_));
   return NS_PASS(rename_r, r, old, new_);
}

static int ns_utime_r(struct _reent *r, const char *path,
      const struct utimbuf *times)
{
   NS_READ_ONLY(ns_rest(path));
   return NS_PASS(utime_r, r, path, times);
}

static int ns_mkdir_r(struct _reent *r, const char *path, mode_t mode)
{
   NS_READ_ONLY(ns_rest(path));
   return NS_PASS(mkdir_r, r, path, mode);
}

static int ns_rmdir_r(struct _reent *r, const char *path)
{
   NS_READ_ONLY(ns_rest(path));
   return NS_PASS(rmdir_r, r, path);
}

static DIR *ns_opendir_r(struct _reent *r, const char *dirname)
{
   const char *rest = ns_rest(dirname);
   DIR *dirp;
   struct dirent *buf;
   int slot;

   if (!rest)
   {
      if (ns_orig.opendir_r)
         return ns_orig.opendir_r(r, dirname);
      r->_errno = ENOSYS;
      return NULL;
   }
   dirp = (DIR*)calloc(1, sizeof(*dirp));
   buf  = (struct dirent*)calloc(1, sizeof(*buf));
   if (!dirp || !buf)
   {
      free(dirp);
      free(buf);
      r->_errno = ENOMEM;
      return NULL;
   }
   if ((slot = ns_dir_open(rest)) < 0)
   {
      free(dirp);
      free(buf);
      r->_errno = -slot;
      return NULL;
   }
   dirp->dd_fd  = NS_DIR_BASE + slot;
   dirp->dd_buf = buf;
   dirp->dd_len = sizeof(*buf);
   return dirp;
}

/* The next entry into entry: 1, or 0 at the end */
static int ns_readdir_into(DIR *dirp, int slot, struct dirent *entry)
{
   struct ns_info info;
   if (ns_dir_next(slot, entry->d_name, sizeof(entry->d_name), &info) <= 0)
      return 0;
   entry->d_ino     = 0;
   entry->d_type    = info.dir ? DT_DIR : DT_REG;
   entry->d_namlen  = (uint16_t)strlen(entry->d_name);
   entry->d_reclen  = sizeof(*entry);
   entry->d_seekoff = (uint16_t)dirp->dd_seek++;
   return 1;
}

static struct dirent *ns_readdir_r(struct _reent *r, DIR *dirp)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
   {
      if (ns_orig.readdir_r)
         return ns_orig.readdir_r(r, dirp);
      r->_errno = ENOSYS;
      return NULL;
   }
   return ns_readdir_into(dirp, slot, (struct dirent*)dirp->dd_buf)
      ? (struct dirent*)dirp->dd_buf : NULL;
}

static int ns_readdir_r_r(struct _reent *r, DIR *dirp, struct dirent *entry,
      struct dirent **result)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
      return NS_PASS(readdir_r_r, r, dirp, entry, result);
   *result = ns_readdir_into(dirp, slot, entry) ? entry : NULL;
   return 0;
}

static int ns_closedir_r(struct _reent *r, DIR *dirp)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
      return NS_PASS(closedir_r, r, dirp);
   ns_dir_close(slot);
   free(dirp->dd_buf);
   free(dirp);
   return 0;
}

static void ns_rewinddir_r(struct _reent *r, DIR *dirp)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
   {
      if (ns_orig.rewinddir_r)
         ns_orig.rewinddir_r(r, dirp);
      return;
   }
   ns_dir_rewind(slot);
   dirp->dd_seek = 0;
}

static void ns_seekdir_r(struct _reent *r, DIR *dirp, long int loc)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
   {
      if (ns_orig.seekdir_r)
         ns_orig.seekdir_r(r, dirp, loc);
      return;
   }
   ns_dir_seek(slot, loc);
   dirp->dd_seek = (int32_t)ns_dir_tell(slot);
}

static long int ns_telldir_r(struct _reent *r, DIR *dirp)
{
   int slot;
   if (!dirp || !ns_fd_dir(dirp->dd_fd, &slot))
      return NS_PASS(telldir_r, r, dirp);
   return ns_dir_tell(slot);
}

static void ns_hook(void)
{
   if (ns_hooked)
      return;
   ns_orig = __syscalls;
   __syscalls.open_r      = ns_open_r;
   __syscalls.close_r     = ns_close_r;
   __syscalls.read_r      = ns_read_r;
   __syscalls.write_r     = ns_write_r;
   __syscalls.lseek_r     = ns_lseek_r;
   __syscalls.lseek64_r   = ns_lseek64_r;
   __syscalls.fstat_r     = ns_fstat_r;
   __syscalls.fstat64_r   = ns_fstat64_r;
   __syscalls.stat_r      = ns_stat_r;
   __syscalls.stat64_r    = ns_stat64_r;
   __syscalls.ftruncate_r = ns_ftruncate_r;
   __syscalls.truncate_r  = ns_truncate_r;
   __syscalls.fsync_r     = ns_fsync_r;
   __syscalls.link_r      = ns_link_r;
   __syscalls.unlink_r    = ns_unlink_r;
   __syscalls.chmod_r     = ns_chmod_r;
   __syscalls.rename_r    = ns_rename_r;
   __syscalls.utime_r     = ns_utime_r;
   __syscalls.mkdir_r     = ns_mkdir_r;
   __syscalls.rmdir_r     = ns_rmdir_r;
   __syscalls.opendir_r   = ns_opendir_r;
   __syscalls.readdir_r   = ns_readdir_r;
   __syscalls.readdir_r_r = ns_readdir_r_r;
   __syscalls.closedir_r  = ns_closedir_r;
   __syscalls.rewinddir_r = ns_rewinddir_r;
   __syscalls.seekdir_r   = ns_seekdir_r;
   __syscalls.telldir_r   = ns_telldir_r;
   ns_hooked = true;
}

void ps3_net_share_configure(const char *host, unsigned port,
      unsigned timeout)
{
   ns_configure(host, port, timeout);
   /* Only once a server is set: without one, no file call takes a step
    * more than before. The entries stay when the server is cleared, and
    * pass every path on. */
   if (ps3_net_share_enabled())
      ns_hook();
}

/* ---- the system's sysFs calls ---- */

bool ps3_net_fs_stat(const char *path, sysFSStat *st, s32 *ret)
{
   const char *rest = ns_rest(path);
   struct ns_info info;
   if (!rest)
      return false;
   if (ns_stat(rest, &info) < 0)
      *ret = NS_FS_ENOENT;
   else
   {
      memset(st, 0, sizeof(*st));
      st->st_mode    = info.dir ? (S_IFDIR | 0555) : (S_IFREG | 0444);
      st->st_atime   = (time_t)info.mtime;
      st->st_mtime   = (time_t)info.mtime;
      st->st_ctime   = (time_t)info.mtime;
      st->st_size    = (u64)info.size;
      st->st_blksize = NS_CHUNK;
      *ret           = 0;
   }
   return true;
}

bool ps3_net_fs_opendir(const char *path, s32 *fd, s32 *ret)
{
   const char *rest = ns_rest(path);
   int slot;
   if (!rest)
      return false;
   if ((slot = ns_dir_open(rest)) < 0)
      *ret = NS_FS_ENOENT;
   else
   {
      *fd  = NS_DIR_BASE + slot;
      *ret = 0;
   }
   return true;
}

bool ps3_net_fs_readdir(s32 fd, sysFSDirent *entry, u64 *nread, s32 *ret)
{
   struct ns_info info;
   char name[sizeof(entry->d_name)];
   int slot;
   if (!ns_fd_dir(fd, &slot))
      return false;
   if (ns_dir_next(slot, name, sizeof(name), &info) > 0)
   {
      size_t n        = strlen(name);
      memcpy(entry->d_name, name, n + 1);
      entry->d_type   = info.dir ? 1 : 2;   /* directory, regular file */
      entry->d_namlen = (u8)n;
      *nread          = sizeof(*entry);
   }
   else
      *nread = 0;
   *ret = 0;
   return true;
}

bool ps3_net_fs_closedir(s32 fd, s32 *ret)
{
   int slot;
   if (!ns_fd_dir(fd, &slot))
      return false;
   ns_dir_close(slot);
   *ret = 0;
   return true;
}
