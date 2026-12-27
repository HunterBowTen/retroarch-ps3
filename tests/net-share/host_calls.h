// The file calls of a PS3 program, for the network share's tests on Linux: each goes through newlib's table
// __syscalls, as PSL1GHT's newlib sends them, so the share's hook (src/net-share/net_hook.c) sees them.
// t_fopen gives a real FILE on top (fopencookie), for code that uses stdio.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <dirent.h>   // the shim's: PSL1GHT's DIR and struct dirent

extern __thread int t_errno;

int t_open(const char* path, int flags);
int t_close(int fd);
long t_read(int fd, void* buf, size_t len);
int64_t t_lseek(int fd, int64_t pos, int whence);
int t_fstat(int fd, struct stat* st);
int t_stat(const char* path, struct stat* st);
int t_unlink(const char* path);
int t_rename(const char* from, const char* to);
int t_mkdir(const char* path);
int t_rmdir(const char* path);
int t_truncate(const char* path);
DIR* t_opendir(const char* path);
struct dirent* t_readdir(DIR* d);
void t_rewinddir(DIR* d);
int t_closedir(DIR* d);
FILE* t_fopen(const char* path, const char* mode);
