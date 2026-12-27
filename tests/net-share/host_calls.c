// See host_calls.h.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscalls.h>

#include "host_calls.h"

__thread int t_errno;

#define CALL(type, call, ...)            \
    struct _reent r = {0};               \
    type ret = __syscalls.call(&r, __VA_ARGS__); \
    t_errno = r._errno;                  \
    return ret

int t_open(const char* path, int flags) { CALL(int, open_r, path, flags, 0644); }
int t_close(int fd) { CALL(int, close_r, fd); }
long t_read(int fd, void* buf, size_t len) { CALL(long, read_r, fd, buf, len); }
int64_t t_lseek(int fd, int64_t pos, int whence) { CALL(int64_t, lseek64_r, fd, pos, whence); }
int t_fstat(int fd, struct stat* st) { CALL(int, fstat_r, fd, st); }
int t_stat(const char* path, struct stat* st) { CALL(int, stat_r, path, st); }
int t_unlink(const char* path) { CALL(int, unlink_r, path); }
int t_rename(const char* from, const char* to) { CALL(int, rename_r, from, to); }
int t_mkdir(const char* path) { CALL(int, mkdir_r, path, 0755); }
int t_rmdir(const char* path) { CALL(int, rmdir_r, path); }
int t_truncate(const char* path) { CALL(int, truncate_r, path, 0); }
DIR* t_opendir(const char* path) { CALL(DIR*, opendir_r, path); }
struct dirent* t_readdir(DIR* d) { CALL(struct dirent*, readdir_r, d); }
int t_closedir(DIR* d) { CALL(int, closedir_r, d); }
void t_rewinddir(DIR* d) {
    struct _reent r = {0};
    __syscalls.rewinddir_r(&r, d);
}

static ssize_t cookie_read(void* c, char* buf, size_t len) {
    long n = t_read((int)(intptr_t)c, buf, len);
    if (n < 0) errno = t_errno;
    return n;
}
static int cookie_seek(void* c, off64_t* pos, int whence) {
    int64_t at = t_lseek((int)(intptr_t)c, *pos, whence);
    if (at < 0) {
        errno = t_errno;
        return -1;
    }
    *pos = at;
    return 0;
}
static int cookie_close(void* c) { return t_close((int)(intptr_t)c); }

FILE* t_fopen(const char* path, const char* mode) {
    static const cookie_io_functions_t io = {cookie_read, NULL, cookie_seek, cookie_close};
    int fd = t_open(path, strpbrk(mode, "wa+") ? O_RDWR | O_CREAT : O_RDONLY);
    FILE* f;
    if (fd < 0) {
        errno = t_errno;
        return NULL;
    }
    if (!(f = fopencookie((void*)(intptr_t)fd, "r", io))) t_close(fd);
    return f;
}
