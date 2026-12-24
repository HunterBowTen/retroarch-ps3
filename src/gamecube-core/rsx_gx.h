/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp. Draws the GameCube's picture on the RSX. */
#ifndef RSX_GX_H
#define RSX_GX_H

#include "common/cx_types.h"

struct CxSystem;
struct CxGxBackend;

struct RsxGxStats
{
	u32 draws, batches, vertices, copies, screens, shaders, vertexPrograms, constants, uploads, skipped, lists, listVertices;
	u32 textureKb, textures;
	u64 waited, textureTime, shaderTime;  /* time base ticks */
};

/* context: the frontend's gcmContextData; io: main memory that the RSX can read. */
bool rsx_gx_attach(void *context, void *io, u32 bytes, CxSystem *s);
void rsx_gx_detach(void);
CxGxBackend *rsx_gx_backend(void);
/* Before the engine runs: the frontend has used the RSX since, so nothing of its state is known. */
void rsx_gx_begin(void);
void rsx_gx_end(void);
/* The picture that the game copied to this address of its memory. False: none. number: another one for each picture. */
bool rsx_gx_picture(u32 address, u32 *offset, u32 *pitch, u32 *w, u32 *h, u32 *number);
void rsx_gx_stats(RsxGxStats *out);
extern void (*rsx_gx_log)(const char *line);

#endif
