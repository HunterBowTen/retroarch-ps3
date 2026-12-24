/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Can a program on the PS3 catch its own access to memory that isn't there, and go on? The "fastmem" of HarissaCube's
 * recompiler needs that (docs/internal/gamecube-core-next.md). Built by scripts/gamecube-core-fault.sh; it writes
 * fault-test.txt line by line, so that the last line tells where it stopped, and leaves by itself.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <altivec.h>
#undef vector
#undef bool
#undef pixel
#include <ppu-lv2.h>
#include <sys/event_queue.h>
#include <sys/memory.h>
#include <sys/process.h>
#include <sys/systime.h>
#include <sys/thread.h>

SYS_PROCESS_PARAM(1001, 0x100000)

#define LOG "/dev_hdd0/home/00000001/retrorsx/fault-test.txt"
#define MB  (1u << 20)

/* The system watches a region only if the SPUs have no access to it: with "any" or without rights it answers 80010002
 * (tried on the PS3 with pages of 64 KB and 1 MB, 256 and 512 MB). RPCS3 takes everything. */
#define RIGHTS (SYS_MEMORY_PAGE_SIZE_1M | SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_HANDLER)

static void say(const char *f, ...)
{
	char s[400];
	va_list a;
	va_start(a, f);
	vsnprintf(s, sizeof s, f, a);
	va_end(a);
	FILE *o = fopen(LOG, "a");
	if (o)
	{
		fprintf(o, "%s\n", s);
		fflush(o);
		fsync(fileno(o));
		fclose(o);
	}
	printf("%s\n", s);
}

struct Context { u64 gpr[32]; u32 cr, reserved; u64 xer, lr, ctr, pc; };

LV2_SYSCALL notify(u32 start, sys_event_queue_t q) { lv2syscall2(327, start, q); return_to_user_prog(s32); }
LV2_SYSCALL context_of(sys_ppu_thread_t t, Context *c) { lv2syscall2(58, t, (u64)c); return_to_user_prog(s32); }

/* Code that the test changes, in the program's own text as the recompiler's is. */
static u32 code[16384] __attribute__((aligned(65536), section(".text"), used));

static enum { MAP, PATCH } way;
static volatile u32 faults, bad;
static sys_event_t last;
static Context ctx;
static s32 got_context, recovered;
static u32 slow_at;  /* index in code[] */
static sys_mem_id_t page;
static sys_event_queue_t queue;

static void flush(void *at)
{
	__asm__ volatile("dcbst 0,%0; sync; icbi 0,%0; sync; isync" : : "r"(at) : "memory");
}

static void handler(void *)
{
	sys_event_t e;
	while (!sysEventQueueReceive(queue, &e, 0))
	{
		const sys_ppu_thread_t who = (u32)e.data_2;
		last = e;
		got_context = context_of(who, &ctx);
		if (way == MAP)
		{
			if (sysMMapperMapMemory((u32)e.data_1 & ~(MB - 1), page, SYS_MEMORY_PROT_READ_WRITE))
				bad++;
		}
		else
		{
			u32 *at = (u32 *)(uintptr_t)ctx.pc;
			if (got_context || at < code || at >= code + 16384)
			{
				say("   the handler can't tell where the thread stopped: context %08x, pc %016llx, code at %p; leaving", (unsigned)got_context, (unsigned long long)ctx.pc, (void *)code);
				for (int i = 0; i < 37; i += 4)
					say("   %2d: %016llx %016llx %016llx %016llx", i, (unsigned long long)((u64 *)&ctx)[i], (unsigned long long)(i < 36 ? ((u64 *)&ctx)[i + 1] : 0),
					    (unsigned long long)(i < 35 ? ((u64 *)&ctx)[i + 2] : 0), (unsigned long long)(i < 34 ? ((u64 *)&ctx)[i + 3] : 0));
				sysProcessExit(1);
			}
			*at = 0x48000000u | (u32)(((code + slow_at) - at) * 4);
			flush(at);
		}
		faults++;
		recovered = sysThreadRecoverPageFault(who);
	}
	sysThreadExit(0);
}

/* r3: address, r5: window, r6: value to store. Gives r3. */
static u32 call(u32 at, u32 ea, u32 window, u32 value)
{
	register u64 r3 __asm__("r3") = ea;
	register u64 r5 __asm__("r5") = window;
	register u64 r6 __asm__("r6") = value;
	register u64 r7 __asm__("r7") = (u64)(uintptr_t)(code + at);
	__asm__ volatile("mtctr 7; bctrl" : "+r"(r3), "+r"(r5), "+r"(r6), "+r"(r7) : : "r0", "r4", "r8", "r9", "r10", "r11", "r12", "ctr", "lr", "cr0", "memory");
	return (u32)r3;
}

static bool registers_kept(u32 at)
{
	static const u32 in[4] __attribute__((aligned(16))) = { 0x11111111, 0x22222222, 0x33333333, 0x44444444 };
	static u32 out[4] __attribute__((aligned(16)));
	double f = 0;
	const double fi = 1234.5;
	u64 cr = 0, ctr = 0, r14 = 0;
	u32 v = 0;
	__asm__ volatile(
		"lvx 20,0,%[in]; fmr 20,%[fi]; li 14,0x4321; li 0,0x777; mtctr 0; lis 0,0x5a5a; ori 0,0,0x5a5a; mtcr 0;"
		"lwz %[v],0(%[at]);"
		"mfcr %[cr]; mfctr %[ctr]; mr %[r14],14; fmr %[f],20; stvx 20,0,%[out]"
		: [v] "=&b"(v), [cr] "=&r"(cr), [ctr] "=&r"(ctr), [r14] "=&r"(r14), [f] "=&d"(f)
		: [in] "b"(in), [out] "b"(out), [fi] "d"(fi), [at] "b"((u64)at)
		: "r0", "r14", "v20", "fr20", "ctr", "cr0", "cr1", "cr2", "cr3", "cr4", "cr5", "cr6", "cr7", "memory");
	return (u32)cr == 0x5a5a5a5a && ctr == 0x777 && r14 == 0x4321 && f == fi && !memcmp(in, out, 16);
}

static u64 tb(void) { u64 t; __asm__ volatile("mftb %0" : "=r"(t)); return t; }

int main(void)
{
	sys_mem_addr_t window = 0, a = 0;
	sys_mem_id_t ram = 0;
	sys_event_queue_attr_t qa;
	sys_ppu_thread_t t;
	s32 r;
	remove(LOG);
	say("fault test");

	for (u32 size = 0x40000000u; size >= 0x20000000u; size -= 0x10000000u)
	{
		r = sysMMapperAllocateAddress(size, RIGHTS, 0x10000000, &a);
		say("reserve %u MB of addresses: %08x, at %08x", (unsigned)(size >> 20), (unsigned)r, (unsigned)a);
		if (!r && size > 0x20000000u)
			sysMMapperFreeAddress(a);
		else if (!r)
			window = a;
	}
	if (!window)
		return 1;
	r = sysMMapperAllocateMemory(33 * MB, SYS_MEMORY_PAGE_SIZE_1M, &ram);
	say("33 MB of memory: %08x", (unsigned)r);
	r = sysMMapperMapMemory(window, ram, SYS_MEMORY_PROT_READ_WRITE);
	say("mapped at the window's start: %08x", (unsigned)r);
	if (r)
		return 1;
	volatile u32 *m = (volatile u32 *)(uintptr_t)window;
	m[0] = 0xCAFE0001; m[33 * MB / 4 - 1] = 0xCAFE0002;
	say("written and read: %08x %08x", (unsigned)m[0], (unsigned)m[33 * MB / 4 - 1]);

	memset(&qa, 0, sizeof qa);
	qa.attr_protocol = SYS_EVENT_QUEUE_PRIO;
	qa.type = SYS_EVENT_QUEUE_PPU;
	r = sysEventQueueCreate(&queue, &qa, SYS_EVENT_QUEUE_KEY_LOCAL, 32);
	say("event queue: %08x", (unsigned)r);
	r = notify(window, queue);
	say("ask for page faults: %08x", (unsigned)r);
	if (r)
		return 1;
	r = sysThreadCreate(&t, handler, NULL, 100, 0x10000, THREAD_JOINABLE, (char *)"faults");
	r |= sysMMapperAllocateMemory(MB, SYS_MEMORY_PAGE_SIZE_1M, &page);
	say("handler and a spare page: %08x", (unsigned)r);

	/* 1: the handler puts memory there */
	const u32 hole = window + 0x0C008000u;
	way = MAP;
	say("1. reading %08x, where nothing is", (unsigned)hole);
	u32 v = *(volatile u32 *)(uintptr_t)hole;
	say("   went on: value %08x, faults %u, bad %u, event %016llx %016llx %016llx %016llx, context %08x, pc %08llx, recover %08x", (unsigned)v, (unsigned)faults, (unsigned)bad,
	    (unsigned long long)last.source, (unsigned long long)last.data_1, (unsigned long long)last.data_2, (unsigned long long)last.data_3, (unsigned)got_context,
	    (unsigned long long)ctx.pc, (unsigned)recovered);
	r = sysMMapperUnmapMemory(hole & ~(MB - 1), &page);
	const bool kept = registers_kept(hole);
	say("   registers after a fault: %s (unmap %08x, faults %u)", kept ? "kept" : "CHANGED", (unsigned)r, (unsigned)faults);
	r = sysMMapperUnmapMemory(hole & ~(MB - 1), &page);

	/* 2: the handler changes the instruction into a branch, as the recompiler wants. RPCS3 stops at the first write. */
	say("2. writing code");
	code[0] = 0x546400FEu;                       /* rlwinm r4,r3,0,3,31 */
	code[1] = 0x7C65202Eu;                       /* lwzx r3,r5,r4 */
	code[2] = 0x4E800020u;                       /* blr */
	code[4] = 0x546400FEu;
	code[5] = 0x7CC5212Eu;                       /* stwx r6,r5,r4 */
	code[6] = 0x38600055u;                       /* li r3,0x55 */
	code[7] = 0x4E800020u;
	code[8] = 0x38601234u;                       /* the slow way: li r3,0x1234 */
	code[9] = 0x4E800020u;
	flush(code);
	way = PATCH;
	slow_at = 8;
	say("   ordinary load through the window: %08x", (unsigned)call(0, 0x80000000u, window, 0));
	say("   load from a hardware address, CC008000");
	v = call(0, 0xCC008000u, window, 0);
	say("   went on: %08x (00001234 is right), faults %u, bad %u, pc in code[%d], recover %08x", (unsigned)v, (unsigned)faults, (unsigned)bad,
	    (int)((u32 *)(uintptr_t)ctx.pc - code), (unsigned)recovered);
	v = call(0, 0xCC008000u, window, 0);
	say("   again: %08x, faults %u (no new one is right)", (unsigned)v, (unsigned)faults);
	v = call(4, 0xCC008000u, window, 7);
	say("   store: %08x, faults %u, bad %u", (unsigned)v, (unsigned)faults, (unsigned)bad);

	const u32 before = faults;
	u32 wrong = 0;
	u64 t0 = sysGetSystemTime();
	for (int i = 0; i < 2000; i++)
	{
		code[1] = 0x7C65202Eu;
		flush(code + 1);
		wrong += call(0, 0xCC008000u + (i & 63) * 4, window, 0) != 0x1234;
	}
	say("3. 2000 faults: %.1f us each, counted %u, wrong %u", (sysGetSystemTime() - t0) / 2000.0, (unsigned)(faults - before), (unsigned)wrong);

	/* what one access costs with the check and without, in the first-level cache */
	const u32 n = 2000000;
	u64 base = window, ea, c0, c1, c2;
	for (int k = 0; k < 2; k++)
	{
		c0 = tb();
		__asm__ volatile("mtctr %[n]; lis %[ea],-32768; 1:"
			".rept 8; rlwinm 0,%[ea],0,2,6; cmplwi 0,0,0; bne- 2f; rlwinm 4,%[ea],0,7,31; lwzx 6,%[b],4; addi %[ea],%[ea],4; .endr;"
			"rlwinm %[ea],%[ea],0,20,31; oris %[ea],%[ea],0x8000; bdnz 1b; 2:" : [ea] "=&b"(ea) : [n] "r"((u64)n), [b] "b"(base) : "r0", "r4", "r6", "ctr", "cr0");
		c1 = tb();
		__asm__ volatile("mtctr %[n]; lis %[ea],-32768; 1:"
			".rept 8; rlwinm 4,%[ea],0,3,31; lwzx 6,%[b],4; addi %[ea],%[ea],4; .endr;"
			"rlwinm %[ea],%[ea],0,20,31; oris %[ea],%[ea],0x8000; bdnz 1b" : [ea] "=&b"(ea) : [n] "r"((u64)n), [b] "b"(base) : "r0", "r4", "r6", "ctr", "cr0");
		c2 = tb();
	}
	const double cycles = 3192000000.0 / sysGetTimebaseFrequency() / (n * 8.0);
	say("4. cycles for an access: with the check %.2f, without %.2f", (c1 - c0) * cycles, (c2 - c1) * cycles);
	say("done");
	return 0;
}
