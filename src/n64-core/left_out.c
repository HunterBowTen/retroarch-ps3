/* RetroRSX: stands in for the three files of Salsa64 that are GPLv2 only (from GLideN64) and so can't be in a
 * program with RetroArch, which is GPLv3: src/rsp/gfx/f3dex2acclaim.c, f5rogue.c and f5indy.c. The games that
 * need them (Star Wars: Rogue Squadron and Battle for Naboo, Indiana Jones and the Infernal Machine) draw nothing;
 * libretro.c says so in the log. Acclaim's games are drawn as plain F3DEX2 (the core never selects their variant).
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "rsp/gfx/hle.h"

unsigned n64_left_out;  /* display lists that went undrawn */

void gfx_dl_f3dex2acclaim(struct gfx_state *g) { (void)g; n64_left_out++; }
void gfx_dl_f5rogue(struct gfx_state *g) { (void)g; n64_left_out++; }
void gfx_dl_f5indy(struct gfx_state *g) { (void)g; n64_left_out++; }
void gfx_acclaim_light(const struct gfx_state *g, const struct gfx_vtx *v, float rgb[3]) { (void)g; (void)v; (void)rgb; }
