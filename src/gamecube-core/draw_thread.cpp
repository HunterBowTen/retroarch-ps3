/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp.
 *
 * The PS3's processor runs two threads at once. The engine can split its work: the thread that runs the game's code only
 * looks for the ends of the graphics chip's commands and puts them into a ring; this thread carries them out. It has the
 * RSX's command queue while the game's code runs; at the end of each field the caller waits for it and gets the queue back.
 */
#include "draw_thread.h"
#include "hw/cx_hw.h"

#include <string.h>
#include <unistd.h>
#include <ppu-lv2.h>
#include <sys/sem.h>
#include <sys/thread.h>

#define RING_BYTES  (1536u << 10)
#define STACK_BYTES (256u << 10)

static struct
{
	CxSystem *sys;
	CxGpuRing ring;
	sys_ppu_thread_t id;
	sys_sem_t wake;
	volatile u32 quit;
	u64 work, waited, full;
} D;

static void kick(void *) { sysSemPost(D.wake, 1); }

/* The caller waits: really asleep, so that this thread has the processor to itself. */
static void yield(void *) { usleep(50); }

static void special(void *, u32, u32) {}

static void entry(void *)
{
	CxGpuRing *r = &D.ring;
	while (!D.quit)
	{
		if (cx_gpu_ring_consume(r))
			continue;
		/* More comes soon, most of the time. Meanwhile the other thread gets most of the processor. */
		__asm__ volatile("or 1,1,1");
		for (int i = 0; i < 500 && r->wr == r->rd && !D.quit; i++)
			__asm__ volatile("" : : : "memory");
		__asm__ volatile("or 2,2,2");
		if (r->wr != r->rd)
			continue;
		r->sleeping = 1;
		__asm__ volatile("sync");
		if (r->wr == r->rd && !D.quit)
			sysSemWait(D.wake, 4000);
		r->sleeping = 0;
	}
	sysThreadExit(0);
}

bool draw_thread_start(CxSystem *s)
{
	sys_sem_attr_t a;
	sys_ppu_thread_t me;
	s32 priority = 1001;
	if (D.sys || !s->gxBackend)
		return false;
	memset(&D, 0, sizeof D);
	memset(&a, 0, sizeof a);
	a.attr_protocol = SYS_SEM_ATTR_PROTOCOL;
	a.attr_pshared = SYS_SEM_ATTR_PSHARED;
	if (sysSemCreate(&D.wake, &a, 0, 1))
		return false;
	D.ring.kick = kick;
	D.ring.yield = yield;
	D.ring.special = special;
	/* The engine keeps what it worked out from the last registers it saw under this number. */
	s->gpu.bpGen += 0x10000;
	if (cx_gpu_split_begin(s, &D.ring, RING_BYTES))
	{
		sysSemDestroy(D.wake);
		return false;
	}
	D.sys = s;
	sysThreadGetId(&me);
	sysThreadGetPriority(me, &priority);
	if (sysThreadCreate(&D.id, entry, NULL, priority, STACK_BYTES, THREAD_JOINABLE, (char *)"gamecube drawing"))
	{
		cx_gpu_split_end(s);
		sysSemDestroy(D.wake);
		D.sys = NULL;
		return false;
	}
	return true;
}

void draw_thread_wait(void)
{
	if (!D.sys)
		return;
	const u64 t = D.sys->gpu.clock ? D.sys->gpu.clock() : 0;
	cx_gpu_ring_sync(D.sys);
	if (t)
		D.waited += D.sys->gpu.clock() - t;
}

void draw_thread_stop(void)
{
	u64 result;
	if (!D.sys)
		return;
	draw_thread_wait();
	D.quit = 1;
	__asm__ volatile("sync");
	kick(NULL);
	sysThreadJoin(D.id, &result);
	cx_gpu_split_end(D.sys);
	D.sys->gpu.bpGen += 0x20000;
	sysSemDestroy(D.wake);
	D.sys = NULL;
}

bool draw_thread_on(void) { return D.sys != NULL; }

void draw_thread_times(u64 *work, u64 *waited, u64 *full)
{
	const u64 now = D.sys ? D.ring.rs->gpu.ticksParse : 0;
	*work = now < D.work ? 0 : now - D.work;
	*waited = D.waited;
	*full = D.ring.producerWaits - D.full;
	D.work = now;
	D.waited = 0;
	D.full = D.ring.producerWaits;
}
