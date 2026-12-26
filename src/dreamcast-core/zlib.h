/* SPDX-License-Identifier: GPL-3.0-or-later
 * What NotDC's CHD reader needs of zlib: see inflate.c. */
#ifndef DREAMCAST_CORE_ZLIB_H
#define DREAMCAST_CORE_ZLIB_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char Bytef;
typedef unsigned int uInt;
typedef unsigned long uLong;
typedef void *voidpf;
typedef voidpf (*alloc_func)(voidpf opaque, uInt items, uInt size);
typedef void (*free_func)(voidpf opaque, voidpf address);
typedef struct z_stream_s
{
	Bytef *next_in;
	uInt avail_in;
	uLong total_in;
	Bytef *next_out;
	uInt avail_out;
	uLong total_out;
	void *state;
	alloc_func zalloc;
	free_func zfree;
	voidpf opaque;
} z_stream;
enum { Z_OK = 0, Z_STREAM_END = 1, Z_DATA_ERROR = -3, Z_MEM_ERROR = -4 };
#define Z_FINISH  4
#define MAX_WBITS 15
#define inflateInit2 dc_inflateInit2
#define inflateReset dc_inflateReset
#define inflateEnd   dc_inflateEnd
#define inflate      dc_inflate
int inflateInit2(z_stream *z, int bits);
int inflateReset(z_stream *z);
int inflateEnd(z_stream *z);
int inflate(z_stream *z, int flush);
#ifdef __cplusplus
}
#endif
#endif
