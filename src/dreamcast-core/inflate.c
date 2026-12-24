/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * EXPERIMENT: the four zlib functions that NotDC's CHD reader calls, on RetroArch's own decompressor. The reader
 * always gives a whole raw stream and room for all of it. */
#include <encodings/deflate.h>
#include "zlib.h"

int inflateInit2(z_stream *z, int bits)
{
	z->state = rinflate_new(bits);
	return z->state ? Z_OK : Z_MEM_ERROR;
}

int inflateReset(z_stream *z)
{
	rinflate_reset(z->state, -MAX_WBITS);
	return Z_OK;
}

int inflateEnd(z_stream *z)
{
	if (z->state)
		rinflate_free(z->state);
	z->state = NULL;
	return Z_OK;
}

int inflate(z_stream *z, int flush)
{
	size_t got = 0, made = 0;
	int rc;
	(void)flush;
	rinflate_set_in(z->state, z->next_in, z->avail_in);
	rinflate_set_out(z->state, z->next_out, z->avail_out);
	rc = rinflate_process(z->state, &got, &made);
	z->next_in += got;
	z->avail_in -= got;
	z->total_in += got;
	z->next_out += made;
	z->avail_out -= made;
	z->total_out += made;
	return rc == RDEFLATE_PROCESS_END ? Z_STREAM_END : rc < 0 ? Z_DATA_ERROR : Z_OK;
}
