/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * EXPERIMENT: Salsa64's RSX drawing code with another start and end: its memory shared with the RSX goes into
 * the frontend's buffer, which is mapped already, and it can be ended, since a libretro core's graphics context
 * can go and come back while the game runs. scripts/n64-core.sh makes rdp_small.c: rdp.c with less of that memory.
 */
#include <malloc.h>
#include <stdint.h>

#include <rsx/rsx.h>
#include "rsxkit/rsxkit.h"

static uint8_t *room;
static uint32_t room_bytes;
static bool in_room;

static void *pool_memory(size_t align, size_t bytes)
{
	if (align != 1u << 20)  /* not the pool */
		return memalign(align, bytes);
	in_room = room && bytes <= room_bytes;
	return in_room ? room : memalign(align, (bytes + 0xFFFFF) & ~(size_t)0xFFFFF);
}

static int pool_map(void *ptr, uint32_t bytes, uint32_t *offset)
{
	if (in_room)
		return rsxAddressToOffset(ptr, offset) ? RSXKIT_EARG : RSXKIT_OK;
	return rsxkit_map_main(ptr, (bytes + 0xFFFFF) & ~0xFFFFFu, offset);
}

#define memalign        pool_memory
#define rsxkit_map_main pool_map
#include "rdp_small.c"
#undef memalign
#undef rsxkit_map_main

#include "rsx.h"

int salsa64_rdp_core_begin(void *at, uint32_t bytes, uint32_t scale, bool *shared)
{
	uintptr_t first = ((uintptr_t)at + 65535) & ~(uintptr_t)65535;
	uint32_t skip = (uint32_t)(first - (uintptr_t)at);
	int rc;
	room = at && bytes > skip ? (uint8_t *)first : NULL;
	room_bytes = room ? bytes - skip : 0;
	rc = salsa64_rdp_init(scale);  /* 0: what the picture's height allows */
	*shared = in_room;
	if (rc != RSXKIT_OK && rdp.pool) {  /* not mapped */
		if (!in_room)
			free(rdp.pool);
		rdp.pool = NULL;
	}
	return rc;
}

void salsa64_rdp_core_end(void)
{
	if (!rdp.ready)
		return;
	salsa64_rdp_shutdown();
	if (in_room)
		rsxkit_finish();  /* the RSX may still read from it */
	else if (rsxkit_unmap_main(rdp.pool) == RSXKIT_OK)
		free(rdp.pool);
	rdp.pool = NULL;
}
