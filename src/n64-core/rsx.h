/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef N64_CORE_RSX_H
#define N64_CORE_RSX_H
#include <stdbool.h>
#include <stdint.h>

/* rsxkit_core.c: rsxkit on the frontend's context. 0 on success. */
int rsxkit_core_attach(void *context, uint32_t w, uint32_t h);
void rsxkit_core_detach(void);
void rsxkit_core_frame_begin(void);
/* The picture just drawn, and swaps to the other one. */
void rsxkit_core_frame_image(uint32_t *offset, uint32_t *pitch);
/* The frontend used the queue: nothing rsxkit set before counts any more. */
void rsxkit_core_frontend_drew(void);

/* rdp_core.c: starts the drawing code. Its 30 MB of memory shared with the RSX go into `room` (the part of the
 * frontend's buffer that a core may use) if they fit, else into a buffer of its own. 0 on success. */
int salsa64_rdp_core_begin(void *room, uint32_t bytes, uint32_t scale, bool *shared);
/* Ends it and gives a buffer of its own back (salsa64_rdp_shutdown keeps it). */
void salsa64_rdp_core_end(void);
#endif
