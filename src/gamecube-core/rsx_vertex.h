/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp. Vertex programs for the RSX that transform and light as the GameCube
 * does. Nothing here needs a PS3: tests/gamecube-core/vertex.cpp compares them with the engine's own transform. */
#ifndef RSX_VERTEX_H
#define RSX_VERTEX_H

#include "gx/cx_gx.h"

enum
{
	VP_MAX = 440,               /* instructions; the RSX has room for 512 */
	VP_CONSTS = CX_VS_CONSTS,   /* the engine's (CxGxVsDraw::consts) come first, then these */
	VP_OWN_CONSTS = 2
};
extern const float vp_own_consts[VP_OWN_CONSTS][4];

struct VpProgram
{
	u32 count, regs;
	u32 inputs;     /* bit per vertex attribute */
	u32 outputs;    /* as in rsxVertexProgram */
	bool overflow;
	u32 code[VP_MAX][4];
};

/* Vertex attributes that the program reads, in the order in which the engine stores them (4 floats each). */
u32 vp_attributes(u32 inputs, u8 out[16]);
void vp_build(VpProgram *p, const CxGxVsKey *k);
/* Bit per texture coordinate whose third component may differ from 1. */
u32 vp_projected(const CxGxVsKey *k, const float (*consts)[4]);

#endif
