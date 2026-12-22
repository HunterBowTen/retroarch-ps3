// glibc's opendir/readdir behind small handles (host_dir.c), for host_syscalls.c.
#pragma once
#include <stddef.h>
int host_dir_open(const char* path);
// 1 with the next entry, 0 at the end
int host_dir_next(int handle, char* name, size_t len, int* is_dir);
void host_dir_rewind(int handle);
int host_dir_close(int handle);
