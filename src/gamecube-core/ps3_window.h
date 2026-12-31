/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef PS3_WINDOW_H
#define PS3_WINDOW_H

#include "common/cx_types.h"

/* The engine's cx_window_reserve(), cx_window_commit() and cx_window_free() for the PS3 are in ps3_window.cpp. */

struct Ps3WindowStats
{
	u32 faults;       /* accesses the recompiler sent to its slow way */
	u32 lost;         /* faults nothing could be done about */
	u32 lostPc, lostAddress;
};
extern Ps3WindowStats ps3_window_stats;

/* Called on the handler's thread when a fault is not the recompiler's: the thread that made it can't go on. */
extern void (*ps3_window_lost)(u32 pc, u32 address);

#endif
