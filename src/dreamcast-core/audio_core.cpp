/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * EXPERIMENT: replaces NotDC's ps3/ps3_audio.cpp (GPLv3), with the same functions. The ring and the step from
 * 44.1 to 48 kHz are as there. RetroArch plays the sound, so nothing opens the PS3's audio port, and nothing
 * waits for the ring: retro_run empties it after each field.
 */
#include "types.h"
#include "ps3/ps3_audio.h"
#include "core.h"

#define OUT_RATE    48000
#define IN_RATE     44100
#define RING_FRAMES 8192

/* An SPU may write the frames and ring_wr itself (NotDC's SPE AICA Sound). */
static f32 ring[RING_FRAMES * 2] __attribute__((aligned(16)));
static volatile u32 ring_wr, ring_rd;
static s16 prev_l, prev_r;
static u32 phase;
static bool on;

void ps3_audio_init() { on = false; }
void ps3_audio_term() { on = false; }
void ps3_audio_stats() {}
void ps3_audio_aica_ready() { on = true; }

void ps3_audio_push_sample(s16 l, s16 r)
{
	const f32 scale = 1.0f / (32768.0f * OUT_RATE);
	if (!on)
		return;
	for (; phase < OUT_RATE; phase += IN_RATE)
	{
		const u32 w = ring_wr, s = (w & (RING_FRAMES - 1)) * 2;
		if (w - ring_rd >= RING_FRAMES)
			continue;
		ring[s] = (f32)(prev_l * (s32)(OUT_RATE - phase) + l * (s32)phase) * scale;
		ring[s + 1] = (f32)(prev_r * (s32)(OUT_RATE - phase) + r * (s32)phase) * scale;
		__sync_synchronize();
		ring_wr = w + 1;
	}
	phase -= OUT_RATE;
	prev_l = l;
	prev_r = r;
}

void ps3_audio_ring_info(u32 *ring_ea, u32 *frames, u32 *wr_ea, u32 *rd_ea, u32 *wr_now)
{
	*ring_ea = (u32)(uintptr_t)ring;
	*frames = RING_FRAMES;
	*wr_ea = (u32)(uintptr_t)&ring_wr;
	*rd_ea = (u32)(uintptr_t)&ring_rd;
	*wr_now = ring_wr;
}

u64 ps3_audio_spu_wait(u32 end) { (void)end; return 0; }
u32 ps3_audio_fill() { return on ? ring_wr - ring_rd : RING_FRAMES; }

static s16 sample(f32 v)
{
	v *= 32768.0f;
	return (s16)(v < -32768.0f ? -32768.0f : v > 32767.0f ? 32767.0f : v);
}

extern "C" uint32_t dc_audio_take(int16_t *out, uint32_t max)
{
	const u32 rd = ring_rd;
	u32 n = ring_wr - rd;
	__sync_synchronize();
	/* The SPU does not look at the reader: after a long stop only the newest are whole. */
	n = n > RING_FRAMES ? RING_FRAMES : n;
	n = n > max ? max : n;
	for (u32 i = 0; i < n; i++)
	{
		const u32 s = ((rd + i) & (RING_FRAMES - 1)) * 2;
		out[2 * i] = sample(ring[s]);
		out[2 * i + 1] = sample(ring[s + 1]);
	}
	__sync_synchronize();
	ring_rd = rd + n;
	return n;
}
