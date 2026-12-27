/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The game's file through stdio alone: its size, and a piece of it at a place. Nothing of the engine or
 * of libretro is used here, so the tests of the PS3 Net Server share read a game through these same lines
 * (tests/net-share/n64_test.c). On the PS3 each call below reaches a drive, or the share, through newlib's
 * table of file calls.
 */
#ifndef N64_GAME_FILE_H
#define N64_GAME_FILE_H
#include <stdint.h>
#include <stdio.h>

/* The size of a file just opened, which is left at its start; -1 when the file cannot tell. */
static long game_file_size(FILE *file)
{
	long size;
	if (fseek(file, 0, SEEK_END))
		return -1;
	size = ftell(file);
	if (fseek(file, 0, SEEK_SET))
		return -1;
	return size;
}

/* From here on each read goes to the drive as it was asked: for pieces read at places of their own. */
static void game_file_unbuffered(FILE *file)
{
	setvbuf(file, NULL, _IONBF, 0);
}

/* `bytes` at `off` (salsa64_rompg's reader): how many were read, fewer only at the file's end; -1 when the
 * read failed. One thread at a time. */
static int game_file_read_at(void *file, uint64_t off, uint8_t *to, size_t bytes)
{
	if (fseek(file, (long)off, SEEK_SET))
		return -1;
	bytes = fread(to, 1, bytes, file);
	if (!ferror((FILE *)file))
		return (int)bytes;
	clearerr((FILE *)file);
	return -1;
}

#endif
