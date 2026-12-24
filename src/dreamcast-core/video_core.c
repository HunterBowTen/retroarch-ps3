/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * EXPERIMENT: replaces NotDC's ps3/ps3_video.c (GPLv3), with the same functions.
 *
 * NotDC starts the RSX, sets the TV mode and flips. In a core the frontend does that, so here the "display
 * buffers" are pictures in video memory. A finished one is handed to RetroArch, which draws it. Both sides
 * write to the same command queue, one after the other, so a picture can be drawn on again as soon as the
 * other one has been handed over.
 */
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <rsx/rsx.h>

#include "ps3_phase.h"
#include "ps3_rsxwatch.h"
#include "ps3_video.h"
#include "core.h"

#define PICTURES  2
#define HOST_ROOM (6u << 20)  /* what ps3_video_host_spare() gives in NotDC */
#define NS_MAX_W  1280
#define NS_MAX_H  960

int ps3rsxd_init(void *ctx, u32 w, u32 h);
void ps3rsxd_vring_begin(void);
void ps3rsxd_vring_end(void);
void ps3rsxd_mem_term(void);

static struct
{
	gcmContextData *ctx;
	u8 *io;                /* main memory that the RSX reads: the frontend's */
	u32 io_bytes, w, h, pitch;
	void *color[PICTURES], *depth, *rtt;
	u32 color_off[PICTURES], depth_off, rtt_off, target_off;
	int cur, last;         /* last: the picture handed over, -1 = none */
	int ready, waits;
	void *back;            /* read-back */
	u32 back_off, back_bytes;
	u32 ref, frames;
	struct { void *depth; u32 depth_off, w, h; int on, same; } ns;
} V = { .last = -1, .ref = 0x44430000 };  /* not a value the frontend waits for */

bool dc_video_attach(void *context, void *io, uint32_t io_bytes, uint32_t w, uint32_t h)
{
	const uintptr_t at = ((uintptr_t)io + 0xFFFF) & ~(uintptr_t)0xFFFF;
	const u32 lost = (u32)(at - (uintptr_t)io), back = (w * h * 4 + 0xFFFF) & ~0xFFFFu;
	if (io_bytes < lost + HOST_ROOM + back)
		return false;
	V.ctx = context;
	V.io = (u8 *)at;
	V.io_bytes = io_bytes - lost;
	V.w = w;
	V.h = h;
	V.pitch = w * 4;
	V.back = V.io + HOST_ROOM;
	/* A game may read back a picture of up to 1024 x 1024. */
	V.back_bytes = V.io_bytes - HOST_ROOM < (4u << 20) ? back : back > (4u << 20) ? back : 4u << 20;
	return gcmAddressToOffset(V.back, &V.back_off) == 0;
}

void dc_video_detach(void)
{
	ps3_video_term();
	V.ctx = NULL;
}

bool dc_video_image(uint32_t *offset, uint32_t *pitch, uint32_t *w, uint32_t *h)
{
	if (!V.ready || V.last < 0)
		return false;
	*offset = V.color_off[V.last];
	*pitch = V.pitch;
	*w = V.w;
	*h = V.h;
	return true;
}

uint32_t dc_video_frames(void) { return V.frames; }

static void set_surface(u32 color_off, u32 pitch, u32 depth_off, u32 depth_pitch, u32 w, u32 h)
{
	gcmSurface sf;
	int i;
	memset(&sf, 0, sizeof(sf));
	V.target_off = color_off;
	sf.colorFormat = GCM_SURFACE_A8R8G8B8;
	sf.colorTarget = GCM_SURFACE_TARGET_0;
	for (i = 0; i < 4; i++)
	{
		sf.colorLocation[i] = GCM_LOCATION_RSX;
		sf.colorOffset[i] = color_off;
		sf.colorPitch[i] = i ? 64 : pitch;
	}
	sf.depthFormat = GCM_SURFACE_ZETA_Z24S8;
	sf.depthLocation = GCM_LOCATION_RSX;
	sf.depthOffset = depth_off;
	sf.depthPitch = depth_pitch;
	sf.type = GCM_SURFACE_TYPE_LINEAR;
	sf.antiAlias = GCM_SURFACE_CENTER_1;
	sf.width = w;
	sf.height = h;
	rsxSetSurface(V.ctx, &sf);
}

static void *local(u32 bytes, u32 *off)
{
	void *p = rsxMemalign(64, bytes);
	if (p)
		rsxAddressToOffset(p, off);
	return p;
}

/* Everything of the state that the frontend leaves and NotDC takes for granted (it expects a fresh RSX). */
static void undo_frontend(void)
{
	u32 i;
	rsxSetColorMask(V.ctx, GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B | GCM_COLOR_MASK_A);
	rsxSetColorMaskMrt(V.ctx, 0);
	rsxSetStencilTestEnable(V.ctx, GCM_FALSE);
	rsxSetLogicOpEnable(V.ctx, GCM_FALSE);
	rsxSetPolygonOffsetFillEnable(V.ctx, GCM_FALSE);
	for (i = 0; i < 16; i++)
		rsxBindVertexArrayAttrib(V.ctx, i, 0, 0, 0, 0, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
	for (i = 0; i < 8; i++)
		rsxSetViewportClip(V.ctx, i, 4095, 4095);
}

int ps3_video_init(void)
{
	int i;
	if (V.ready)
		return 1;
	if (!V.ctx)
		return 0;
	for (i = 0; i < PICTURES; i++)
		if (!(V.color[i] = local(V.pitch * V.h, &V.color_off[i])))
			return 0;
	if (!(V.depth = local(V.pitch * V.h, &V.depth_off)))
		return 0;
	V.rtt = local(V.pitch * V.h, &V.rtt_off);
	V.cur = 0;
	V.last = -1;
	V.waits = 0;
	if (!ps3rsxd_init(V.ctx, V.w, V.h))
	{
		printf("[vid] RSX Direct init failed\n");
		return 0;
	}
	V.ready = 1;
	printf("[vid] %ux%u in the frontend's context, %u KB of its buffer free\n", (unsigned)V.w, (unsigned)V.h, (unsigned)(V.io_bytes >> 10));
	return 1;
}

static int wait_idle(void)
{
	const u32 ref = ++V.ref;
	gcmControlRegister volatile *ctrl = gcmGetControlRegister();
	int i;
	rsxSetReferenceCommand(V.ctx, ref);
	rsxFlushBuffer(V.ctx);
	for (i = 0; i < 20000 && ctrl->ref != ref; i++)
		usleep(100);
	if (ctrl->ref == ref)
		return 1;
	printf("[vid] the RSX did not reach reference %08X in 2 s (it is at %08X)\n", (unsigned)ref, (unsigned)ctrl->ref);
	return 0;
}

static void drop(void **p)
{
	if (*p)
		rsxFree(*p);
	*p = NULL;
}

void ps3_video_term(void)
{
	int i;
	if (!V.ctx)
		return;
	/* The RSX may still read all of it. */
	wait_idle();
	if (V.ready)
		ps3rsxd_mem_term();
	for (i = 0; i < PICTURES; i++)
		drop(&V.color[i]);
	drop(&V.depth);
	drop(&V.rtt);
	drop(&V.ns.depth);
	memset(&V.ns, 0, sizeof(V.ns));
	V.last = -1;
	V.waits = V.ready = 0;
}

void ps3_video_size(u32 *w, u32 *h)
{
	*w = V.w;
	*h = V.h;
}

static int begin(u32 off)
{
	undo_frontend();
	set_surface(off, V.pitch, V.depth_off, V.pitch, V.w, V.h);
	ps3rsxd_vring_begin();
	return 1;
}

int ps3_video_begin_frame(void) { return V.ready && begin(V.color_off[V.cur]); }
int ps3_video_begin_rtt(void) { return V.ready && V.rtt && begin(V.rtt_off); }
int ps3_video_wait_free(u32 ms) { (void)ms; return V.ready; }

int ps3_video_target(void *mem, u32 pitch, u32 w, u32 h, int scene)
{
	u32 off;
	if (!V.ready || !mem || w > NS_MAX_W || h > NS_MAX_H)
		return 0;
	if (!V.ns.depth && !(V.ns.depth = local(NS_MAX_W * 4 * NS_MAX_H, &V.ns.depth_off)))
		return 0;
	if (rsxAddressToOffset(mem, &off) != 0)
		return 0;
	set_surface(off, pitch, V.ns.depth_off, NS_MAX_W * 4, w, h);
	if (scene)
	{
		V.ns.same = w == V.ns.w && h == V.ns.h;
		V.ns.w = w;
		V.ns.h = h;
	}
	V.ns.on = scene;
	return 1;
}

void ps3_video_target_frame(void)
{
	set_surface(V.color_off[V.cur], V.pitch, V.depth_off, V.pitch, V.w, V.h);
	V.ns.on = 0;
}

void ps3_video_depth_float(int on)
{
	if (V.ready)
		rsxSetDepthFormat(V.ctx, on ? GCM_DEPTH_FORMAT_FLOAT : GCM_DEPTH_FORMAT_FIXED);
}

void ps3_video_end_frame_noflip(void)
{
	ps3rsxd_vring_end();
	rsxFlushBuffer(V.ctx);
}

void ps3_video_end_frame_hold(void)
{
	ps3_video_end_frame_noflip();
	V.waits = 1;
}

/* Instead of a flip: the picture is the frontend's from here. */
static void hand_over(void)
{
	V.waits = 0;
	V.last = V.cur;
	V.cur = (V.cur + 1) % PICTURES;
	V.frames++;
}

void ps3_video_end_frame(void)
{
	ps3_video_end_frame_noflip();
	hand_over();
}

double ps3_video_end_frame_at(u64 target_tb)
{
	(void)target_tb;
	ps3_video_end_frame();
	return 0.0;
}

int ps3_video_flip_held(void)
{
	if (!V.ready || !V.waits)
		return 0;
	hand_over();
	return 1;
}

int ps3_video_held(void) { return V.waits; }
int ps3_video_drain(void) { return V.ready ? wait_idle() : 0; }

const u32 *ps3_video_readback(u32 x, u32 y, u32 w, u32 h, int fixed)
{
	(void)fixed;
	if (!V.ready || !w || !h || x + w > V.w || y + h > V.h || w * h * 4 > V.back_bytes)
		return NULL;
	rsxSetTransferDataMode(V.ctx, GCM_TRANSFER_LOCAL_TO_MAIN);
	rsxSetTransferDataFormat(V.ctx, V.pitch, w * 4, w * 4, h, 1, 1);
	rsxSetTransferDataOffset(V.ctx, V.back_off, V.target_off + (V.h - (y + h)) * V.pitch + x * 4);
	return wait_idle() ? (const u32 *)V.back : NULL;
}

const u32 *ps3_video_grab(u32 x, u32 y, u32 w, u32 h) { return ps3_video_readback(x, y, w, h, 1); }

int ps3_video_carry(void)
{
	if (V.ns.on)
		return V.ns.same;
	if (!V.ready || V.last < 0 || V.last == V.cur || V.target_off != V.color_off[V.cur])
		return 0;
	rsxSetTransferDataMode(V.ctx, GCM_TRANSFER_LOCAL_TO_LOCAL);
	rsxSetTransferDataFormat(V.ctx, V.pitch, V.pitch, V.w * 4, V.h, 1, 1);
	rsxSetTransferDataOffset(V.ctx, V.color_off[V.cur], V.color_off[V.last]);
	return 1;
}

void ps3_video_forget_frame(void) {}

void *ps3_video_host_spare(u32 *bytes, u32 *io_off)
{
	if (!V.ctx || gcmAddressToOffset(V.io, io_off) != 0)
		return NULL;
	*bytes = HOST_ROOM;
	return V.io;
}
