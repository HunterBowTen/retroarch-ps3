/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp. The GameCube's colour stages as an RSX fragment program. */
#ifndef RSX_SHADER_H
#define RSX_SHADER_H

#include "gx/cx_gx.h"

enum { FP_MAX_BLOCKS = 1536, FP_MAX_CONSTS = 256 };  /* a block is 16 bytes: an instruction or its constant */

/* Constants stand in the program itself, so each has to be written there before a draw. */
enum
{
	FC_REG = 0,       /* +register: its value before the first stage */
	FC_KONST = 4,     /* +0..3 */
	FC_ALPHA = 8,     /* the two references of the alpha test, the fixed alpha, what is added to a depth from a texture */
	FC_FOG = 9,
	FC_FOG_COLOR = 10,
	FC_SIZE = 16,     /* +coordinate: its scale to texels */
	FC_MAP = 24,      /* +map: texels to 0..1 */
	FC_IND_MTX = 32,  /* +2 * matrix + row */
	FC_IND_UV = 40,   /* +stage: scale to 0..1 of a look-up */
	FC_UV = 64,       /* +8 * coordinate + map: scale to 0..1 */
	FC_COUNT = 128
};

struct FpProgram
{
	u32 blocks, consts, regs, texcoords;
	int kill, overflow, depth;        /* depth: the program sets it, in R1.z */
	int alphaFunc;                    /* for the RSX's own alpha test: 0-7, with alphaRef[alphaWhich] */
	int alphaWhich;
	struct { u16 block, id; } at[FP_MAX_CONSTS];
	u32 code[FP_MAX_BLOCKS][4];       /* halves of each word swapped, as the RSX reads them */
};

/* projected: bit per coordinate that has a third component other than 1. */
void fp_tev(FpProgram *f, const CxGxPipe *p, u32 projected);
/* depth: the source is a Z24S8 buffer. */
void fp_copy(FpProgram *f, u32 format, int intensity, int depth);
/* mapSize: width and height of what is bound to each map. */
void fp_constant(const CxGxPipe *p, const float mapSize[8][2], u32 id, float out[4]);
static inline u32 fp_word(u32 v) { return v >> 16 | v << 16; }

#endif
