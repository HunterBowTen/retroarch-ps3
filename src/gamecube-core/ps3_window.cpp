/* SPDX-License-Identifier: GPL-2.0-only
 *
 * The game's memory in a window of addresses, for the "fastmem" of HarissaCube's recompiler. Its code then reads and
 * writes the window with no test of the address; an access that isn't to the game's memory (a hardware register) lands
 * where nothing is mapped. The PS3 sends that page fault to an event queue. A thread of ours has the recompiler turn
 * the instruction into a branch to its slow way, and lets the game's thread repeat it.
 *
 * tests/gamecube-core/fault-ps3.cpp tried each step on the PS3 (docs/internal/gamecube-core-next.md). The system
 * watches a region only if the SPUs have no access to it, so the SPUs can't read the game's memory.
 */
#include "ps3_window.h"
#include "common/cx_mem.h"

#include <string.h>
#include <ppu-lv2.h>
#include <lv2/memory.h>
#include <sys/event_queue.h>
#include <sys/memory.h>
#include <sys/thread.h>

int cx_jit_fault(uintptr_t pc, uintptr_t *resume);

#define MB     (1u << 20)
#define REGION (256u << 20)  /* addresses come in pieces of 256 MB */
#define RIGHTS (SYS_MEMORY_PAGE_SIZE_1M | SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_HANDLER)
#define PARTS  4

Ps3WindowStats ps3_window_stats;
void (*ps3_window_lost)(u32 pc, u32 address);

/* What system call 58 fills in: 0x128 bytes. */
struct Context { u64 gpr[32]; u32 cr, reserved; u64 xer, lr, ctr, pc; };

LV2_SYSCALL notify(u32 start, sys_event_queue_t q) { lv2syscall2(327, start, q); return_to_user_prog(s32); }
LV2_SYSCALL context_of(sys_ppu_thread_t t, Context *c) { lv2syscall2(58, t, (u64)(uintptr_t)c); return_to_user_prog(s32); }

static struct
{
	u32 base, size;
	sys_event_queue_t queue;
	sys_ppu_thread_t thread;
	struct { u32 at; sys_mem_id_t id; } part[PARTS];
	unsigned parts;
} W;

static void handler(void *)
{
	static Context c;
	sys_event_t e;
	while (!sysEventQueueReceive(W.queue, &e, 0))
	{
		const sys_ppu_thread_t who = (u32)e.data_2;
		uintptr_t to;
		memset(&c, 0, sizeof c);
		if (!context_of(who, &c) && cx_jit_fault((uintptr_t)c.pc, &to))
			ps3_window_stats.faults++;
		else
		{
			/* Not an access of the recompiler's code: there is no slow way to send it to, and the PS3 can only repeat the
			 * instruction. The thread stays where it is. */
			ps3_window_stats.lost++;
			ps3_window_stats.lostPc = (u32)c.pc;
			ps3_window_stats.lostAddress = (u32)e.data_1;
			if (ps3_window_lost)
				ps3_window_lost((u32)c.pc, (u32)e.data_1);
			continue;
		}
		sysThreadRecoverPageFault(who);
	}
	sysThreadExit(0);
}

u8 *cx_window_reserve(size_t bytes, u32 *pageKb)
{
	const size_t size = (bytes + REGION - 1) & ~(size_t)(REGION - 1);
	sys_event_queue_attr_t qa;
	sys_mem_addr_t a = 0;
	*pageKb = 0;
	/* Only the whole gigabyte. The recompiler's code reaches any place in it (an address with its two highest bits
	 * cut off), and the PS3 tells us of a fault only inside the region: an access beyond a smaller one would stop the
	 * program. On the Xbox 360 every fault comes to the engine, so there a smaller window does. */
	if (W.base || bytes < (1u << 30) || sysMMapperAllocateAddress(size, RIGHTS, REGION, &a) || !a)
		return NULL;
	memset(&qa, 0, sizeof qa);
	qa.attr_protocol = SYS_EVENT_QUEUE_PRIO;
	qa.type = SYS_EVENT_QUEUE_PPU;
	if (sysEventQueueCreate(&W.queue, &qa, SYS_EVENT_QUEUE_KEY_LOCAL, 32))
	{
		sysMMapperFreeAddress(a);
		return NULL;
	}
	/* The handler runs before any thread of the program's: the one that stopped waits for it. */
	if (notify(a, W.queue) || sysThreadCreate(&W.thread, handler, NULL, 100, 0x10000, THREAD_JOINABLE, (char *)"fastmem"))
	{
		sysEventQueueDestroy(W.queue, SYS_EVENT_QUEUE_FORCE_DESTROY);
		sysMMapperFreeAddress(a);
		return NULL;
	}
	W.base = a;
	W.size = size;
	W.parts = 0;
	memset(&ps3_window_stats, 0, sizeof ps3_window_stats);
	*pageKb = 1024;
	return (u8 *)(uintptr_t)a;
}

int cx_window_commit(u8 *at, size_t bytes)
{
	const u32 a = (u32)(uintptr_t)at, size = (u32)((bytes + MB - 1) & ~(size_t)(MB - 1));
	sys_mem_id_t id;
	if (!W.base || W.parts == PARTS || (a & (MB - 1)) || a < W.base || a - W.base > W.size - size)
		return -1;
	if (sysMMapperAllocateMemory(size, SYS_MEMORY_PAGE_SIZE_1M, &id))
		return -1;
	if (sysMMapperMapMemory(a, id, SYS_MEMORY_PROT_READ_WRITE))
	{
		sysMMapperFreeMemory(id);
		return -1;
	}
	memset(at, 0, size);
	W.part[W.parts].at = a;
	W.part[W.parts++].id = id;
	return 0;
}

void cx_window_free(u8 *base, size_t)
{
	u64 gone;
	if (!W.base || (u32)(uintptr_t)base != W.base)
		return;
	/* Without its queue the handler leaves. */
	sysEventQueueDestroy(W.queue, SYS_EVENT_QUEUE_FORCE_DESTROY);
	sysThreadJoin(W.thread, &gone);
	for (unsigned i = 0; i < W.parts; i++)
	{
		sys_mem_id_t id = W.part[i].id;
		sysMMapperUnmapMemory(W.part[i].at, &id);
		sysMMapperFreeMemory(W.part[i].id);
	}
	sysMMapperFreeAddress(W.base);
	memset(&W, 0, sizeof W);
}
