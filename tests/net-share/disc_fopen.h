// Forced into the compile of the PlayStation core's disc image code (gcc -include): its fopen becomes
// t_fopen, which opens through newlib's table as fopen does on the PS3 (host_calls.h).
#pragma once
#include <stdio.h>
FILE* t_fopen(const char* path, const char* mode);
#define fopen t_fopen
