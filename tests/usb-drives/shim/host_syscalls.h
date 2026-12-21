// The console's side of the file calls in the drive tests (host_syscalls.c): newlib's __syscalls table and
// PSL1GHT's sysFs calls, served by the host, which src/usb-drives passes every path but its drives' to.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// The system has mounted USB port N as /dev_usb00N (a FAT32 drive): src/usb-drives must leave it alone.
void host_system_usb(int port, int mounted);
// How many calls reached the host's side (newlib's table or sysFs), to prove a call was passed through.
unsigned long host_passed(void);
#ifdef __cplusplus
}
#endif
