// Host stand-in for PSL1GHT's dirent.h: its DIR and struct dirent, whose fields src/usb-drives fills in
// (glibc's DIR is opaque). opendir() and friends go through __syscalls, as in PSL1GHT's newlib.
#pragma once
#include <stdint.h>
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DT_UNKNOWN 0
#define DT_DIR 1
#define DT_REG 2
#define DT_LNK 3
#ifndef MAXPATHLEN
#define MAXPATHLEN 1024
#endif
typedef struct _dirdesc {
    int32_t dd_fd;
    int32_t dd_loc;
    int32_t dd_size;
    void* dd_buf;
    size_t dd_len;
    int32_t dd_seek;
    int32_t dd_rewind;
    int32_t dd_flags;
} DIR;
struct dirent {
    ino_t d_ino;
    uint8_t d_type;
    uint16_t d_seekoff;
    uint16_t d_reclen;
    uint16_t d_namlen;
    char d_name[MAXPATHLEN + 1];
};
#ifdef __cplusplus
}
#endif
