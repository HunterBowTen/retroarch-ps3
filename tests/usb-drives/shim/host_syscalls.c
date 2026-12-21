// newlib's __syscalls table and PSL1GHT's sysFs calls for the drive tests, served by the host as PSL1GHT
// serves them by lv2: src/usb-drives replaces the table's file entries and passes every other path here.
// /dev_usb000 to /dev_usb007 exist only when a test says the system mounted that port (host_system_usb).
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <dirent.h>
#include <sys/syscalls.h>
#include <lv2/sysfs.h>

#include "host_dir.h"
#include "host_syscalls.h"

static int g_system_usb[8];
static unsigned long g_passed;

void host_system_usb(int port, int mounted) {
    if (port >= 0 && port < 8) g_system_usb[port] = mounted;
}

unsigned long host_passed(void) { return g_passed; }

// -1 when the path is not /dev_usbNNN; else whether the system has mounted that port
static int system_usb(const char* path) {
    int port;
    char rest;
    if (sscanf(path, "/dev_usb%3d%c", &port, &rest) < 1 || strncmp(path, "/dev_usb", 8)) return -1;
    return port >= 0 && port < 8 && g_system_usb[port];
}

#define PASS(call) (++g_passed, call)
#define ERR(ret) (r->_errno = errno, ret)

static int h_open(struct _reent* r, const char* p, int f, int m) { int x = PASS(open(p, f, m)); return x < 0 ? ERR(-1) : x; }
static int h_close(struct _reent* r, int fd) { return PASS(close(fd)) < 0 ? ERR(-1) : 0; }
static _ssize_t h_read(struct _reent* r, int fd, void* b, size_t n) { ssize_t x = PASS(read(fd, b, n)); return x < 0 ? ERR(-1) : x; }
static _ssize_t h_write(struct _reent* r, int fd, const void* b, size_t n) { ssize_t x = PASS(write(fd, b, n)); return x < 0 ? ERR(-1) : x; }
static _off_t h_lseek(struct _reent* r, int fd, _off_t o, int w) { off_t x = PASS(lseek(fd, o, w)); return x < 0 ? ERR(-1) : x; }
static int h_fstat(struct _reent* r, int fd, struct stat* st) { return PASS(fstat(fd, st)) < 0 ? ERR(-1) : 0; }
static int h_stat(struct _reent* r, const char* p, struct stat* st) { return PASS(stat(p, st)) < 0 ? ERR(-1) : 0; }
static int h_ftruncate(struct _reent* r, int fd, off_t n) { return PASS(ftruncate(fd, n)) < 0 ? ERR(-1) : 0; }
static int h_truncate(struct _reent* r, const char* p, off_t n) { return PASS(truncate(p, n)) < 0 ? ERR(-1) : 0; }
static int h_fsync(struct _reent* r, int fd) { return PASS(fsync(fd)) < 0 ? ERR(-1) : 0; }
static int h_link(struct _reent* r, const char* a, const char* b) { return PASS(link(a, b)) < 0 ? ERR(-1) : 0; }
static int h_unlink(struct _reent* r, const char* p) { return PASS(unlink(p)) < 0 ? ERR(-1) : 0; }
static int h_chmod(struct _reent* r, const char* p, mode_t m) { return PASS(chmod(p, m)) < 0 ? ERR(-1) : 0; }
static int h_rename(struct _reent* r, const char* a, const char* b) { return PASS(rename(a, b)) < 0 ? ERR(-1) : 0; }
static int h_utime(struct _reent* r, const char* p, const struct utimbuf* t) { return PASS(utime(p, t)) < 0 ? ERR(-1) : 0; }
static int h_mkdir(struct _reent* r, const char* p, mode_t m) { return PASS(mkdir(p, m)) < 0 ? ERR(-1) : 0; }
static int h_rmdir(struct _reent* r, const char* p) { return PASS(rmdir(p)) < 0 ? ERR(-1) : 0; }

// A host directory behind PSL1GHT's DIR: dd_fd is host_dir.c's handle
static DIR* h_opendir(struct _reent* r, const char* path) {
    int handle = PASS(host_dir_open(path));
    DIR* d;
    if (handle < 0) { r->_errno = errno ? errno : ENOENT; return NULL; }
    d = (DIR*)calloc(1, sizeof(*d));
    d->dd_fd = handle;
    d->dd_buf = calloc(1, sizeof(struct dirent));
    d->dd_len = sizeof(struct dirent);
    return d;
}
static struct dirent* h_readdir(struct _reent* r, DIR* d) {
    struct dirent* e = (struct dirent*)d->dd_buf;
    int is_dir;
    (void)r;
    ++g_passed;
    if (!host_dir_next(d->dd_fd, e->d_name, sizeof(e->d_name), &is_dir)) return NULL;
    e->d_type = is_dir ? DT_DIR : DT_REG;
    e->d_namlen = (uint16_t)strlen(e->d_name);
    return e;
}
static int h_readdir_r(struct _reent* r, DIR* d, struct dirent* entry, struct dirent** result) {
    struct dirent* e = h_readdir(r, d);
    if (e) memcpy(entry, e, sizeof(*entry));
    *result = e ? entry : NULL;
    return 0;
}
static int h_closedir(struct _reent* r, DIR* d) {
    (void)r;
    ++g_passed;
    host_dir_close(d->dd_fd);
    free(d->dd_buf);
    free(d);
    return 0;
}
static void h_rewinddir(struct _reent* r, DIR* d) { (void)r; ++g_passed; host_dir_rewind(d->dd_fd); d->dd_seek = 0; }
static void h_seekdir(struct _reent* r, DIR* d, long loc) { (void)r; (void)d; (void)loc; ++g_passed; }
static long h_telldir(struct _reent* r, DIR* d) { (void)r; ++g_passed; return d->dd_seek; }

struct __syscalls_t __syscalls = {
    .close_r = h_close,
    .open_r = h_open,
    .read_r = h_read,
    .write_r = h_write,
    .lseek_r = h_lseek,
    .lseek64_r = h_lseek,
    .fstat_r = h_fstat,
    .fstat64_r = h_fstat,
    .stat_r = h_stat,
    .stat64_r = h_stat,
    .ftruncate_r = h_ftruncate,
    .truncate_r = h_truncate,
    .fsync_r = h_fsync,
    .link_r = h_link,
    .unlink_r = h_unlink,
    .chmod_r = h_chmod,
    .rename_r = h_rename,
    .utime_r = h_utime,
    .mkdir_r = h_mkdir,
    .rmdir_r = h_rmdir,
    .closedir_r = h_closedir,
    .opendir_r = h_opendir,
    .readdir_r = h_readdir,
    .readdir_r_r = h_readdir_r,
    .rewinddir_r = h_rewinddir,
    .seekdir_r = h_seekdir,
    .telldir_r = h_telldir,
};

// ---- sysFs ----

#define FS_ENOENT ((s32)0x80010006)

s32 sysFsStat(const char* path, sysFSStat* st) {
    struct stat hs;
    int usb = system_usb(path);
    ++g_passed;
    memset(st, 0, sizeof(*st));
    if (usb >= 0) {
        if (!usb) return FS_ENOENT;
        st->st_mode = S_IFDIR | 0777;
        return 0;
    }
    if (stat(path, &hs) < 0) return FS_ENOENT;
    st->st_mode = (int32_t)hs.st_mode;
    st->st_mtime = hs.st_mtime;
    st->st_size = (uint64_t)hs.st_size;
    st->st_blksize = (uint64_t)hs.st_blksize;
    return 0;
}

s32 sysFsOpendir(const char* path, s32* fd) {
    int handle;
    ++g_passed;
    if (system_usb(path) >= 0 || (handle = host_dir_open(path)) < 0) return FS_ENOENT;
    *fd = handle;
    return 0;
}

s32 sysFsReaddir(s32 fd, sysFSDirent* entry, u64* nread) {
    char name[1024];
    int is_dir;
    ++g_passed;
    *nread = 0;
    if (host_dir_next(fd, name, sizeof(name), &is_dir)) {
        snprintf(entry->d_name, sizeof(entry->d_name), "%.255s", name);
        entry->d_namlen = (uint8_t)strlen(entry->d_name);
        entry->d_type = is_dir ? 1 : 2;
        *nread = sizeof(*entry);
    }
    return 0;
}

s32 sysFsClosedir(s32 fd) {
    ++g_passed;
    return host_dir_close(fd) < 0 ? FS_ENOENT : 0;
}
