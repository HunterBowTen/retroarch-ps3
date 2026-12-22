// Host stand-in for PSL1GHT's sys/file.h: the console's own file system calls. libntfs_ext's ps3_io.c sends
// paths that are not NTFS (/dev_hdd0, /dev_usb000) to them; src/usb-drives gives it NTFS paths only, so every
// call fails here (lv2_host.c).
#pragma once
#include <stdint.h>
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SYS_O_RDONLY 000000
#define SYS_O_WRONLY 000001
#define SYS_O_RDWR 000002
#define SYS_O_ACCMODE 000003
#define SYS_O_CREAT 000100
#define SYS_O_EXCL 000200
#define SYS_O_TRUNC 001000
#define SYS_O_APPEND 002000
#define SYS_O_MSELF 010000
#define FS_S_IFMT 0170000
// glibc's st_atime and friends are macros for st_atim.tv_sec: timespec fields let code written for
// PSL1GHT (st->st_mtime) compile unchanged.
#include <time.h>
typedef struct {
    int32_t st_mode;
    int32_t st_uid;
    int32_t st_gid;
    struct timespec st_atim;
    struct timespec st_mtim;
    struct timespec st_ctim;
    uint64_t st_size;
    uint64_t st_blksize;
} sysFSStat;
typedef struct {
    uint8_t d_type;
    uint8_t d_namlen;
    char d_name[256];
} sysFSDirent;
int32_t sysLv2FsOpen(const char* path, int32_t oflags, int32_t* fd, uint32_t mode, const void* arg, uint64_t argsize);
int32_t sysLv2FsClose(int32_t fd);
int32_t sysLv2FsRead(int32_t fd, void* ptr, uint64_t len, uint64_t* read);
int32_t sysLv2FsWrite(int32_t fd, const void* ptr, uint64_t len, uint64_t* written);
int32_t sysLv2FsLSeek64(int32_t fd, int64_t offset, int32_t whence, uint64_t* position);
int32_t sysLv2FsFStat(int32_t fd, sysFSStat* stat);
int32_t sysLv2FsStat(const char* path, sysFSStat* stat);
int32_t sysLv2FsLink(const char* from, const char* to);
int32_t sysLv2FsUnlink(const char* path);
int32_t sysLv2FsRmdir(const char* path);
int32_t sysLv2FsRename(const char* from, const char* to);
int32_t sysLv2FsMkdir(const char* path, int32_t mode);
int32_t sysLv2FsOpenDir(const char* path, int32_t* fd);
int32_t sysLv2FsReadDir(int32_t fd, sysFSDirent* entry, uint64_t* read);
int32_t sysLv2FsCloseDir(int32_t fd);
int32_t sysLv2FsChmod(const char* path, int32_t mode);
int32_t sysLv2FsFsync(int32_t fd);
int32_t sysLv2FsFtruncate(int32_t fd, uint64_t size);
int32_t sysLv2FsTruncate(const char* path, uint64_t size);
int32_t sysLv2FsUtime(const char* path, const void* times);
int32_t sysLv2FsGetFreeSize(const char* path, uint32_t* block_size, uint64_t* free_blocks);
#ifdef __cplusplus
}
#endif
