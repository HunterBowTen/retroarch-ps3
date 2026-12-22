// Host stand-in for PSL1GHT's lv2/sysfs.h: the console file system calls that src/usb-drives passes other
// paths to. host_syscalls.c serves them from the host, and fakes /dev_usbNNN (host_syscalls.h).
#pragma once
#include "../ppu-lv2.h"
#include "../sys/file.h"
#ifdef __cplusplus
extern "C" {
#endif
s32 sysFsStat(const char* path, sysFSStat* stat);
s32 sysFsOpendir(const char* path, s32* fd);
s32 sysFsReaddir(s32 fd, sysFSDirent* entry, u64* read);
s32 sysFsClosedir(s32 fd);
#ifdef __cplusplus
}
#endif
