/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp. The graphics chip's commands on a thread of their own. */
#ifndef DRAW_THREAD_H
#define DRAW_THREAD_H

#include "common/cx_types.h"

struct CxSystem;

/* The engine must have its gxBackend by now, and its processor must not run. False: the caller goes on drawing itself. */
bool draw_thread_start(CxSystem *s);
void draw_thread_stop(void);
bool draw_thread_on(void);
/* Waits until all that the game has asked for so far is drawn. After it the RSX's command queue is the caller's. */
void draw_thread_wait(void);
/* Since the last call: time base ticks at work, and the caller waiting in draw_thread_wait(); and how often the ring was full. */
void draw_thread_times(u64 *work, u64 *waited, u64 *full);

#endif
