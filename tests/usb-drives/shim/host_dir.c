// glibc's directory calls for host_syscalls.c, which sees PSL1GHT's DIR instead (shim/dirent.h); built
// without the shim on the include path.
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include "host_dir.h"

enum { kDirs = 32 };
static DIR* g_dirs[kDirs];

int host_dir_open(const char* path) {
    for (int i = 0; i < kDirs; ++i)
        if (!g_dirs[i]) return (g_dirs[i] = opendir(path)) ? i : -1;
    return -1;
}

int host_dir_next(int handle, char* name, size_t len, int* is_dir) {
    struct dirent* e;
    if (handle < 0 || handle >= kDirs || !g_dirs[handle] || !(e = readdir(g_dirs[handle]))) return 0;
    snprintf(name, len, "%s", e->d_name);
    *is_dir = e->d_type == DT_DIR;
    return 1;
}

void host_dir_rewind(int handle) {
    if (handle >= 0 && handle < kDirs && g_dirs[handle]) rewinddir(g_dirs[handle]);
}

int host_dir_close(int handle) {
    if (handle < 0 || handle >= kDirs || !g_dirs[handle]) return -1;
    closedir(g_dirs[handle]);
    g_dirs[handle] = NULL;
    return 0;
}
