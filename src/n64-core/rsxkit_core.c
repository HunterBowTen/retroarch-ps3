/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * EXPERIMENT: Salsa64's graphics library (lib/rsxkit) on RetroArch's graphics context.
 *
 * rsxkit_init starts the RSX, sets the TV mode and flips. In a libretro core the frontend owns all of
 * that, so this file replaces video.c's start and end: it takes the frontend's command queue, and the
 * "screen" is a pair of pictures in RSX memory that the frontend then draws.
 */
#include "video.c"

#include "rsx.h"

int rsxkit_core_attach(void *context, uint32_t w, uint32_t h)
{
	struct rsxkit_state *g = &rsxkit_g;
	int i;

	memset(g, 0, sizeof *g);
	g->ctx = context;
	g->fp_3d = -1;
	g->screen.width = w;
	g->screen.height = h;
	g->screen.aspect = 4.0f / 3.0f;
	g->color_pitch = w * 4;
	*(volatile u32 *)gcmGetLabelAddress(RSXKIT_LABEL_FINISH) = 0;
	*(volatile u32 *)gcmGetLabelAddress(RSXKIT_LABEL_FENCE) = 0;
	__sync_synchronize();
	for (i = 0; i < 2; i++) {
		if (!(g->color_buf[i] = rsxMemalign(64, h * g->color_pitch)))
			goto fail;
		rsxAddressToOffset(g->color_buf[i], &g->color_offset[i]);
	}
	if (alloc_screen_depth() != RSXKIT_OK)
		goto fail;
	rsxkit_forget_state();
	return RSXKIT_OK;
fail:
	free_screen_buffers();
	g->ctx = NULL;
	return RSXKIT_ENOMEM;
}

void rsxkit_core_detach(void)
{
	if (!rsxkit_g.ctx)
		return;
	rsxkit_finish();
	rsxkit_fb_shutdown();
	rsxkit_3d_shutdown();
	rsxkit_target_shutdown();
	rsxkit_post_shutdown();
	free_screen_buffers();
	rsxkit_g.ctx = NULL;
}

void rsxkit_core_frame_begin(void)
{
	struct rsxkit_state *g = &rsxkit_g;
	rsxkit_reserve(256);
	rsxkit_bind_screen();
	rsxSetClearColor(g->ctx, 0);
	rsxSetClearDepthStencil(g->ctx, 0xFFFFFF00u);
	rsxClearSurface(g->ctx, GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B | GCM_CLEAR_A | GCM_CLEAR_S | GCM_CLEAR_Z);
}

void rsxkit_core_frame_image(uint32_t *offset, uint32_t *pitch)
{
	struct rsxkit_state *g = &rsxkit_g;
	*offset = g->color_offset[g->cur];
	*pitch = g->color_pitch;
	g->cur ^= 1;
}

void rsxkit_core_frontend_drew(void)
{
	rsxkit_forget_state();
}
