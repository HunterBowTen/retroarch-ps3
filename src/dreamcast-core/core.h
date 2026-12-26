/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef DREAMCAST_CORE_H
#define DREAMCAST_CORE_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* video_core.c: NotDC's screen on the frontend's RSX context. */
bool dc_video_attach(void *context, void *io, uint32_t io_bytes, uint32_t w, uint32_t h);
void dc_video_detach(void);
/* The last finished picture. False: there is none yet. */
bool dc_video_image(uint32_t *offset, uint32_t *pitch, uint32_t *w, uint32_t *h);
uint32_t dc_video_frames(void);

/* audio_core.cpp: takes up to `max` frames of 48 kHz stereo out of the sound ring. */
uint32_t dc_audio_take(int16_t *out, uint32_t max);

/* input_core.cpp */
struct dc_pad
{
   uint16_t buttons;   /* key_CONT_* bits, set = pressed */
   uint8_t lt, rt;
   int8_t x, y, rx, ry;
};
void dc_input_set(uint32_t port, bool connected, const struct dc_pad *pad);
bool dc_input_rumble(uint32_t port, uint16_t *strength);  /* true: it changed */

/* libretro.cpp */
int dc_printf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif
#endif
