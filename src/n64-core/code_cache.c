/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Where the recompiler's code goes on a PS3. Two ways, as in the PlayStation core
 * (docs/internal/ps1-dynarec.md):
 *   HEN: the end of the program's text segment, which HEN leaves writable. Salsa64's rec_cache.c
 *   tests it first. If the test fails, pages from PS3MAPI as below: HEN's payload is a port of Cobra
 *   and has the same call.
 *   Custom firmware with Cobra: pages from its PS3MAPI. The text segment is locked there, and Salsa64's
 *   author saw a thread hang on writing to it, so it isn't tried.
 */
#include "code_cache.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef __PSL1GHT__
#include <ppu-lv2.h>
#include <sys/process.h>

#include "platform/ps3/rec_cache.h"

#define PS3MAPI       0x7777
#define PAGE_ALLOCATE 0x33
#define PAGE_FREE     0x34
#define PAGE_FLAGS    0x2f
#define TEST_TAG      "salsa64-core-1"  /* a new one repeats the test on HEN */

static uint64_t pages[2];  /* the address in this process, and the kernel's */
static size_t pages_bytes;

static int is_hen(void)
{
	lv2syscall1(8, 0x1337);
	return_to_user_prog(int);
}

/* pid is an argument on purpose: lv2syscallN loads the registers one by one, so a call among its values
 * (sysProcessGetPid() is a system call too) overwrites those already loaded, and Cobra gets nonsense. */
static int page_allocate(sys_pid_t pid, size_t bytes)
{
	lv2syscall8(8, PS3MAPI, PAGE_ALLOCATE, pid, bytes, 0, PAGE_FLAGS, 1, (uintptr_t)pages);
	return_to_user_prog(int);
}

static int page_free(sys_pid_t pid)
{
	lv2syscall5(8, PS3MAPI, PAGE_FREE, pid, PAGE_FLAGS, (uintptr_t)pages);
	return_to_user_prog(int);
}

void *code_cache_open(size_t *bytes, const char *marker, char *how, size_t n)
{
	/* Salsa64's author measured 17 MB of code in GoldenEye; a full cache drops its oldest part. */
	static const unsigned sizes[] = { 16, 8, 4 };
	char hen[176] = "";  /* on HEN after a failed test: why, in front of what PS3MAPI then gave */
	int rc = 0;
	size_t i;

	if (pages[0]) {  /* a Reset: keep them */
		*bytes = pages_bytes;
		snprintf(how, n, "%u MB at %08x from PS3MAPI, kept", (unsigned)(pages_bytes >> 20), (unsigned)pages[0]);
		return (void *)(uintptr_t)pages[0];
	}
	if (is_hen() == 0x1337) {
		char why[128];
		bool first;
		salsa64_ps3_rec_probe_start(marker, TEST_TAG);
		if (salsa64_ps3_rec_probe_wait(why, sizeof why, &first)) {
			*bytes = SALSA64_REC_CACHE_BYTES;
			snprintf(how, n, "%u MB in the text segment (HEN; %s)", SALSA64_REC_CACHE_BYTES >> 20, why);
			return salsa64_ps3_rec_cache();
		}
		snprintf(hen, sizeof hen, "HEN, the test of the text segment failed (%s); ", why);
	}
	for (i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
		pages[0] = pages[1] = 0;
		rc = page_allocate(sysProcessGetPid(), (size_t)sizes[i] << 20);
		if (rc)
			continue;
		if (pages[0] && pages[1] && pages[0] == (uint32_t)pages[0]) {
			*bytes = pages_bytes = (size_t)sizes[i] << 20;
			memset((void *)(uintptr_t)pages[0], 0, *bytes);
			snprintf(how, n, "%s%u MB at %08x from PS3MAPI", hen, sizes[i], (unsigned)pages[0]);
			return (void *)(uintptr_t)pages[0];
		}
		if (pages[0] && pages[1])
			page_free(sysProcessGetPid());
		rc = -1;
	}
	pages[0] = pages[1] = 0;
	if (hen[0])
		snprintf(how, n, "%sPS3MAPI: %08x", hen, (unsigned)rc);
	else
		snprintf(how, n, "neither HEN nor PS3MAPI: %08x", (unsigned)rc);
	return NULL;
}

void code_cache_close(void)
{
	if (pages[0] && !page_free(sysProcessGetPid()))
		pages[0] = pages[1] = 0;
}

#else  /* big-endian PowerPC Linux, for tests */
#include <sys/mman.h>
static void *mem;
#define TEST_BYTES (16u << 20)

void *code_cache_open(size_t *bytes, const char *marker, char *how, size_t n)
{
	(void)marker;
	if (!mem) {
		mem = mmap(NULL, TEST_BYTES, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (mem == MAP_FAILED)
			mem = NULL;
	}
	*bytes = TEST_BYTES;
	snprintf(how, n, mem ? "mmap" : "mmap failed");
	return mem;
}

void code_cache_close(void)
{
	if (mem)
		munmap(mem, TEST_BYTES);
	mem = NULL;
}
#endif
