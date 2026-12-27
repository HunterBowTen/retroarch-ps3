// A second library that takes over newlib's file calls the way the NTFS and exFAT drives' library does, for
// the test of the two installed in either order: it serves the one file /otherdrive:/hello and passes every
// other path to the entries it found in the table.
#include <errno.h>
#include <string.h>
#include <sys/syscalls.h>

#include "other_hook.h"

#define OTHER_FD 0x5A00
static struct __syscalls_t orig;
static const char text[] = "hello from the other drive";
static size_t pos;

static int o_open(struct _reent* r, const char* path, int flags, int mode) {
    if (strncmp(path, "/otherdrive:/", 13)) return orig.open_r(r, path, flags, mode);
    if (strcmp(path + 13, "hello")) {
        r->_errno = ENOENT;
        return -1;
    }
    pos = 0;
    return OTHER_FD;
}
static _ssize_t o_read(struct _reent* r, int fd, void* buf, size_t len) {
    size_t left = sizeof(text) - 1 - pos;
    if (fd != OTHER_FD) return orig.read_r(r, fd, buf, len);
    if (len > left) len = left;
    memcpy(buf, text + pos, len);
    pos += len;
    return (_ssize_t)len;
}
static int o_close(struct _reent* r, int fd) { return fd == OTHER_FD ? 0 : orig.close_r(r, fd); }
static int o_stat(struct _reent* r, const char* path, struct stat* st) {
    if (strncmp(path, "/otherdrive:/", 13)) return orig.stat_r(r, path, st);
    if (strcmp(path + 13, "hello")) {
        r->_errno = ENOENT;
        return -1;
    }
    memset(st, 0, sizeof(*st));
    st->st_mode = S_IFREG | 0444;
    st->st_size = sizeof(text) - 1;
    return 0;
}

void other_hook_install(void) {
    orig = __syscalls;
    __syscalls.open_r = o_open;
    __syscalls.read_r = o_read;
    __syscalls.close_r = o_close;
    __syscalls.stat_r = o_stat;
}
const char* other_hook_text(void) { return text; }
