/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp.
 *
 * Draws the GameCube's picture on the RSX, in the frontend's command queue. The engine writes the vertices as the game
 * stores them and the RSX transforms and lights them (CxGxBackend::vsBegin, rsx_vertex.cpp); lines and points come as
 * triangles that the engine has transformed on the main processor (CxGxBackend::draw). What the registers mean follows
 * HarissaCube's renderer for the Xbox 360, platform/xbox360/xb_gx.cpp.
 *
 * The GameCube draws into a small memory of its own (EFB) and copies parts of it to main memory, as a texture or as
 * the picture for the TV. Here the EFB and all copies stay in video memory; the engine's main memory never gets them.
 *
 * Left out: "z freeze" (logged) and reading the EFB back.
 */
#include "rsx_gx.h"
#include "rsx_shader.h"
#include "rsx_vertex.h"
#include "hw/cx_hw.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <rsx/rsx.h>

#define LABEL       201                 /* 198 and 199 are the frontend's */
#define SEGMENTS    8
#define EFB_PITCH   (CX_EFB_W * 4)
#define XF_VIEWPORT 0x101A
#define LIST_VERTICES (12u << 20)       /* bytes of video memory for display lists that the game draws again and again */
#define LIST_INDEXES (2u << 20)
#define MAX_TEXTURES (160u << 20)       /* bytes; the frontend needs some video memory too */

void (*rsx_gx_log)(const char *line);

struct Memory { void *at; u32 offset, bytes; };

struct Texture
{
	Texture *next;
	u64 key, hash, quick;
	Memory mem;
	u32 w, h, pitch, levels;
	u32 checked, used, gen, inval;
};
struct Copy
{
	Memory mem;
	u32 address, end, w, h, pitch, made, used;
	bool valid;
};
struct Program
{
	Program *next;
	u64 key;
	FpProgram *fp;
};
struct VertexProgram
{
	VertexProgram *next;
	u64 key;
	VpProgram *vp;
	u8 attributes[16];
	u32 elements, stride;
	u32 start, generation;  /* where it stands in the RSX's own memory for vertex programs */
};
struct Unit
{
	u32 offset, sampler;
	float size[2];
};

enum { BUCKETS = 1024, COPIES = 32, SCREENS = 4, GARBAGE = 512, COPY_PROGRAMS = 32 };

static struct
{
	gcmContextData *ctx;
	CxSystem *sys;
	Memory color, depth;
	/* main memory for vertices and programs, used round and round */
	u8 *io;
	u32 ioOffset, segment, used, segmentBytes;
	u32 fence, fences[SEGMENTS];
	/* what the RSX is set to; 0 or ~0 = unknown */
	bool ready, open, efb;
	const VertexProgram *vertex;
	u32 vertexSegment, vertexBase;
	u32 vpNext, vpGeneration;
	u32 serial, copyGen, projected, drawnCopies;
	float drawnZ[2];
	const Program *program;
	u32 programSegment;
	float consts[FP_MAX_CONSTS][4];
	Unit units[8];
	u32 cull, zMode, blend, mask, alpha, scissor[2];
	float zScale, zOffset;
	/* triangles waiting for their draw command */
	u32 first, count;
	bool indexed;
	u32 usedIndexes, vertexBytes;  /* the indexes stand at the end of each segment, behind vertexBytes */
	/* vertex constants: what the engine has changed since they were last sent */
	u64 dirtyMtx;
	u32 dirtyNrm, dirtyMisc;
	float sent[VP_CONSTS - 136][4];  /* from 136 on, as last sent */
	u32 vsProjected, pendingBytes;
	u64 vsKey;
	/* display lists kept in video memory: vertices, then indexes; all given up at once when it is full */
	Memory lists;
	u32 listVertices, listIndexes, listGen, listsFull, listsPaused;

	u32 frame, copyCount;
	Texture *textures[BUCKETS];
	u32 textureBytes, textureCount;
	Program *programs[BUCKETS];
	VertexProgram *vertexPrograms[BUCKETS];
	FpProgram *copyPrograms[COPY_PROGRAMS];
	Copy copies[COPIES], screens[SCREENS];
	struct { void *at; u32 fence; } garbage[GARBAGE];
	u32 garbageIn, garbageOut;
	RsxGxStats stats;
	CxGxBackend backend;
} G;

static void say(const char *fmt, ...)
{
	char text[256];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(text, sizeof text, fmt, ap);
	va_end(ap);
	if (rsx_gx_log)
		rsx_gx_log(text);
}

static void once(u32 bit, const char *what)
{
	static u32 said;
	if (!(said & bit))
		say("not drawn as on a GameCube: %s", what);
	said |= bit;
}

static u64 ticks(void)
{
	u64 t;
	do
		__asm__ volatile("mftb %0" : "=r"(t));
	while (!(u32)t);
	return t;
}

/* ---- waiting for the RSX, memory ---- */

static u32 put_fence(void)
{
	rsxSetWriteBackendLabel(G.ctx, LABEL, ++G.fence);
	return G.fence;
}

static bool reached(u32 fence) { return (s32)(*(volatile u32 *)gcmGetLabelAddress(LABEL) - fence) >= 0; }

static void wait_for(u32 fence)
{
	if (reached(fence))
		return;
	const u64 t = ticks();
	rsxFlushBuffer(G.ctx);
	for (int i = 0; i < 40000 && !reached(fence); i++)
		usleep(50);
	if (!reached(fence))
		say("the RSX did not reach %08x in 2 s (it is at %08x)", (unsigned)fence, (unsigned)*(volatile u32 *)gcmGetLabelAddress(LABEL));
	G.stats.waited += ticks() - t;
}

static void collect(bool all)
{
	while (G.garbageOut != G.garbageIn && (all || reached(G.garbage[G.garbageOut % GARBAGE].fence)))
		rsxFree(G.garbage[G.garbageOut++ % GARBAGE].at);
}

/* The RSX may still read it: freed when it has passed this point. */
static void release(Memory *m)
{
	if (!m->at)
		return;
	if (G.garbageIn - G.garbageOut == GARBAGE)
	{
		wait_for(G.garbage[G.garbageOut % GARBAGE].fence);
		collect(false);
	}
	if (G.garbageIn - G.garbageOut < GARBAGE)
	{
		/* Everything given up before the next fence belongs to that one. */
		G.garbage[G.garbageIn % GARBAGE].at = m->at;
		G.garbage[G.garbageIn++ % GARBAGE].fence = G.fence + 1;
	}
	memset(m, 0, sizeof *m);
}

static void forget_texture(Texture **at)
{
	Texture *t = *at;
	*at = t->next;
	G.textureBytes -= t->mem.bytes;
	G.textureCount--;
	release(&t->mem);
	free(t);
}

/* Gives up the textures that were not used in the last `age` pictures. */
static void drop_textures(u32 age)
{
	for (u32 b = 0; b < BUCKETS; b++)
		for (Texture **t = &G.textures[b]; *t;)
			if (G.frame - (*t)->used > age)
				forget_texture(t);
			else
				t = &(*t)->next;
}

static bool allocate(Memory *m, u32 bytes)
{
	for (int attempt = 0; attempt < 4; attempt++)
	{
		if ((m->at = rsxMemalign(128, bytes)))
		{
			rsxAddressToOffset(m->at, &m->offset);
			m->bytes = bytes;
			return true;
		}
		drop_textures(attempt ? 1 : 60);
		wait_for(put_fence());
		collect(false);
	}
	say("no video memory for %u KB", (unsigned)(bytes >> 10));
	return false;
}

static void draw_waiting(void);

static void next_segment(void)
{
	draw_waiting();
	G.fences[G.segment] = put_fence();
	G.segment = (G.segment + 1) % SEGMENTS;
	rsxFlushBuffer(G.ctx);
	wait_for(G.fences[G.segment]);
	rsxInvalidateVertexCache(G.ctx);
	G.used = G.usedIndexes = 0;
	G.serial = 0;  /* the next draw loads its program again: the one in use may stand in a part that is written next */
}

/* Room in main memory for the RSX to read; at a multiple of `align` from the start of the current part. */
static u8 *room(u32 bytes, u32 align, u32 *at)
{
	u32 from = (G.used + align - 1) / align * align;
	if (from + bytes > G.vertexBytes)
	{
		next_segment();
		from = 0;
	}
	G.used = from + bytes;
	*at = from;
	return G.io + G.segment * G.segmentBytes + from;
}
static u32 segment_offset(void) { return G.ioOffset + G.segment * G.segmentBytes; }

/* ---- state ---- */

static void unknown_state(void)
{
	G.vertex = NULL;
	G.vpNext = 0;
	G.vpGeneration++;
	G.dirtyMtx = ~0ull;
	G.dirtyNrm = ~0u;
	G.dirtyMisc = ~0u;
	memset(G.sent, 0xFF, sizeof G.sent);
	G.serial = 0;
	G.program = NULL;
	G.efb = false;
	G.cull = G.zMode = G.blend = G.mask = G.alpha = G.scissor[0] = G.scissor[1] = ~0u;
	G.zScale = G.zOffset = -12345;
	for (int i = 0; i < 8; i++)
		G.units[i].offset = G.units[i].sampler = ~0u;
}

static void surface(u32 color, u32 pitch, u32 w, u32 h)
{
	gcmSurface sf;
	memset(&sf, 0, sizeof sf);
	sf.type = GCM_SURFACE_TYPE_LINEAR;
	sf.antiAlias = GCM_SURFACE_CENTER_1;
	sf.colorFormat = GCM_SURFACE_A8R8G8B8;
	sf.colorTarget = GCM_SURFACE_TARGET_0;
	for (int i = 0; i < 4; i++)
	{
		sf.colorLocation[i] = GCM_LOCATION_RSX;
		sf.colorOffset[i] = color;
		sf.colorPitch[i] = i ? 64 : pitch;
	}
	sf.depthFormat = GCM_SURFACE_ZETA_Z24S8;
	sf.depthLocation = GCM_LOCATION_RSX;
	sf.depthOffset = G.depth.offset;
	sf.depthPitch = EFB_PITCH;
	sf.width = w;
	sf.height = h;
	rsxSetSurface(G.ctx, &sf);
}

static void viewport(u32 w, u32 h, float zScale, float zOffset)
{
	const float scale[4] = { w * 0.5f, h * -0.5f, zScale, 0 }, offset[4] = { w * 0.5f, h * 0.5f, zOffset, 0 };
	rsxSetViewport(G.ctx, 0, 0, w, h, 0.0f, 1.0f, scale, offset);
}

static void scissor(u32 x, u32 y, u32 w, u32 h)
{
	const u32 a = x << 16 | y, b = w << 16 | h;
	if (a == G.scissor[0] && b == G.scissor[1])
		return;
	G.scissor[0] = a;
	G.scissor[1] = b;
	rsxSetScissor(G.ctx, x, y, w, h);
}

static void color_mask(u32 rgb, u32 a)
{
	const u32 m = (rgb ? GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B : 0) | (a ? GCM_COLOR_MASK_A : 0);
	if (m != G.mask)
		rsxSetColorMask(G.ctx, G.mask = m);
}

/* What the frontend leaves and this file never sets otherwise. */
static void open_state(void)
{
	if (G.open)
		return;
	G.open = true;
	unknown_state();
	rsxSetColorMaskMrt(G.ctx, 0);
	rsxSetStencilTestEnable(G.ctx, GCM_FALSE);
	rsxSetLogicOpEnable(G.ctx, GCM_FALSE);
	rsxSetPolygonOffsetFillEnable(G.ctx, GCM_FALSE);
	rsxSetShadeModel(G.ctx, GCM_SHADE_MODEL_SMOOTH);
	rsxSetFrontFace(G.ctx, GCM_FRONTFACE_CCW);
	rsxSetZMinMaxControl(G.ctx, 1, 0, 0);
	for (int i = 0; i < 8; i++)
		rsxSetViewportClip(G.ctx, i, 4095, 4095);
	rsxInvalidateTextureCache(G.ctx, GCM_INVALIDATE_TEXTURE);
	rsxInvalidateVertexCache(G.ctx);
	rsxSetUserClipPlaneControl(G.ctx, 0, 0, 0, 0, 0, 0);
	rsxLoadVertexProgramParameterBlock(G.ctx, VP_CONSTS, VP_OWN_CONSTS, vp_own_consts[0]);
}

static void use_efb(void)
{
	open_state();
	if (G.efb)
		return;
	G.efb = true;
	surface(G.color.offset, EFB_PITCH, CX_EFB_W, CX_EFB_H);
	G.zScale = G.zOffset = -12345;
}

/* ---- vertices ---- */

/* Vertices that the engine has transformed: position (4 floats), first colour (4), second colour (4) if there is one,
 * texture coordinates (3 each). */
static u32 stride_of(u32 layout) { return 32 + (layout & 16 ? 16 : 0) + 12 * (layout & 15); }

/* A vertex program that hands everything through: one "move" a value. */
static void pass_through(VpProgram *p, VertexProgram *v, u32 layout)
{
	const auto move = [&](u32 from, u32 to) {
		u32 *w = p->code[p->count++];
		w[0] = 0x401F9C6C;
		w[1] = 0x0040000D | from << 8;
		w[2] = 0x8106C083;
		w[3] = 0x6041FF80 | to << 2;
		p->inputs |= 1u << from;
		v->attributes[v->elements++] = from;
	};
	memset(p, 0, offsetof(VpProgram, code));
	p->regs = 1;
	move(0, 0);
	move(3, 1);
	p->outputs = 5;
	if (layout & 16)
	{
		move(4, 2);
		p->outputs |= 10;
	}
	for (u32 i = 0; i < (layout & 15); i++)
	{
		move(8 + i, 7 + i);
		p->outputs |= 0x4000u << i;
	}
	p->code[p->count - 1][3] |= 1;
	v->stride = stride_of(layout);
}

/* k: the engine's vertices, to be transformed; NULL: `layout`. NULL if it does not fit. */
static VertexProgram *find_vertex_program(const CxGxVsKey *k, u32 layout)
{
	const u64 key = k ? k->hash : layout;
	VertexProgram **b = &G.vertexPrograms[(key ^ key >> 32) % BUCKETS];
	for (VertexProgram *v = *b; v; v = v->next)
		if (v->key == key)
			return v;
	static VpProgram p;
	VertexProgram *v = (VertexProgram *)calloc(1, sizeof *v);
	if (!v)
		return NULL;
	if (k)
	{
		vp_build(&p, k);
		v->elements = vp_attributes(k->inputs, v->attributes);
		v->stride = cx_gx_vs_stride(k->inputs);
		if (p.overflow)
			say("a vertex program is too long: colours %x %x, alpha %x %x", (unsigned)k->color[0], (unsigned)k->color[1], (unsigned)k->alpha[0], (unsigned)k->alpha[1]);
	}
	else
		pass_through(&p, v, layout);
	const u32 bytes = offsetof(VpProgram, code) + p.count * 16;
	if (!(v->vp = (VpProgram *)malloc(bytes)))
	{
		free(v);
		return NULL;
	}
	memcpy(v->vp, &p, bytes);
	v->key = key;
	v->next = *b;
	*b = v;
	G.stats.vertexPrograms++;
	return v;
}

/* From here on, vertex 0 stands at `base` in the current part of main memory, or in G.lists. */
static void use_vertices(VertexProgram *v, u32 base, bool list)
{
	const bool other = v != G.vertex;
	const u32 segment = list ? SEGMENTS : G.segment;
	if (!other && G.vertexSegment == segment && G.vertexBase == base)
		return;
	draw_waiting();
	if (other)
	{
		rsxVertexProgram p;
		memset(&p, 0, sizeof p);
		p.num_regs = v->vp->regs;
		p.input_mask = v->vp->inputs;
		p.output_mask = v->vp->outputs;
		if (v->generation != G.vpGeneration)
		{
			if (G.vpNext + v->vp->count > 512)
			{
				G.vpNext = 0;
				G.vpGeneration++;
			}
			v->start = G.vpNext;
			v->generation = G.vpGeneration;
			G.vpNext += v->vp->count;
			p.num_insn = v->vp->count;
		}
		p.insn_start = v->start;
		rsxLoadVertexProgramBlock(G.ctx, &p, v->vp->code);  /* without instructions: only starts another one */
		for (u32 i = 0; i < 16; i++)
			if (!(v->vp->inputs >> i & 1))
				rsxBindVertexArrayAttrib(G.ctx, i, 0, 0, 0, 0, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
	}
	u32 at = (list ? G.lists.offset : segment_offset()) + base;
	for (u32 e = 0; e < v->elements; e++)
	{
		const u32 a = v->attributes[e], floats = v->key < 32 && a >= 8 ? 3 : 4;
		if (v->vp->inputs >> a & 1)
			rsxBindVertexArrayAttrib(G.ctx, a, 0, at, v->stride, floats, GCM_VERTEX_DATA_TYPE_F32, list ? GCM_LOCATION_RSX : GCM_LOCATION_CELL);
		at += 4 * floats;
	}
	G.vertex = v;
	G.vertexSegment = segment;
	G.vertexBase = base;
}

static void draw_waiting(void)
{
	if (!G.count)
		return;
	if (G.indexed)
		rsxDrawIndexArray(G.ctx, GCM_TYPE_TRIANGLES, segment_offset() + G.vertexBytes + 2 * G.first, G.count, GCM_INDEX_TYPE_16B, GCM_LOCATION_CELL);
	else
		rsxDrawVertexArray(G.ctx, GCM_TYPE_TRIANGLES, G.first, G.count);
	G.stats.batches++;
	G.count = 0;
}

static void send(const float (*c)[4], u32 at, u32 n)
{
	draw_waiting();
	rsxLoadVertexProgramParameterBlock(G.ctx, at, n, c[at]);
	G.stats.constants += n;
}

/* Sends the vertex constants that have changed. */
static void send_constants(const float (*c)[4])
{
	while (G.dirtyMtx)
	{
		const u32 at = __builtin_ctzll(G.dirtyMtx);
		const u64 rest = ~(G.dirtyMtx >> at);
		const u32 n = rest ? __builtin_ctzll(rest) : 64;
		send(c, at, n);
		G.dirtyMtx &= n == 64 ? 0 : ~(((1ull << n) - 1) << at);
	}
	while (G.dirtyNrm)
	{
		const u32 at = __builtin_ctz(G.dirtyNrm), rest = ~(G.dirtyNrm >> at), n = rest ? __builtin_ctz(rest) : 32;
		send(c, 64 + at, n);
		G.dirtyNrm &= n == 32 ? 0 : ~(((1u << n) - 1) << at);
	}
	for (u32 i = 0; i < 8; i++)
		if (G.dirtyMisc >> i & 1)
			send(c, 96 + 5 * i, 5);
	if (G.dirtyMisc & 0x300)
	{
		const u32 to = G.dirtyMisc & 0x200 ? (u32)VP_CONSTS : 176;
		for (u32 i = G.dirtyMisc & 0x100 ? 136 : 176; i < to;)
		{
			u32 n = 0;
			while (i + n < to && memcmp(c[i + n], G.sent[i + n - 136], 16))
				n++;
			if (n)
			{
				send(c, i, n);
				memcpy(G.sent[i - 136], c[i], 16 * n);
			}
			i += n + 1;
		}
	}
	G.dirtyMisc = 0;
}

/* ---- programs ---- */

/* The program with its constants goes into main memory anew each time one of them changes: the RSX may still be
 * reading the last one. */
static void load_program(const FpProgram *f, const float (*consts)[4])
{
	u32 at;
	u32 *to = (u32 *)room(f->blocks * 16, 64, &at);
	memcpy(to, f->code, f->blocks * 16);
	for (u32 i = 0; i < f->consts; i++)
	{
		const u32 *v = (const u32 *)consts[i];
		u32 *c = to + 4 * f->at[i].block;
		for (int k = 0; k < 4; k++)
			c[k] = fp_word(v[k]);
	}
	rsxFragmentProgram p;
	memset(&p, 0, sizeof p);
	p.num_regs = f->regs;
	p.fp_control = 0x40 | (f->kill ? 0x80 : 0) | (f->depth ? 0xE : 0);
	p.texcoords = p.texcoord3D = f->texcoords;
	rsxLoadFragmentProgramLocation(G.ctx, &p, segment_offset() + at, GCM_LOCATION_CELL);
}

static const Program *find_program(const CxGxPipe *p, u32 projected)
{
	const u64 key = p->psHash ^ (u64)(projected + 1) * 0x9E3779B97F4A7C15ull;
	Program **b = &G.programs[(key ^ key >> 32) % BUCKETS];
	for (Program *q = *b; q; q = q->next)
		if (q->key == key)
			return q;
	const u64 t = ticks();
	static FpProgram f;
	fp_tev(&f, p, projected);
	if (f.overflow)
		say("a program of the colour stages is too long");
	Program *q = (Program *)calloc(1, sizeof *q);
	const u32 bytes = offsetof(FpProgram, code) + f.blocks * 16;
	if (!q || !(q->fp = (FpProgram *)malloc(bytes)))
	{
		free(q);
		return NULL;
	}
	memcpy(q->fp, &f, bytes);
	q->key = key;
	q->next = *b;
	*b = q;
	G.stats.shaders++;
	G.stats.shaderTime += ticks() - t;
	if (p->genMode >> 19 & 1)
		once(2, "z freeze");
	return q;
}

/* ---- textures ---- */

static bool upload(Texture *e, const CxGxTex *t)
{
	const u64 start = ticks();
	const u32 levels = cx_gx_tex_levels(t), pitch = (t->width * 4 + 63) & ~63u;
	u32 rows = 0;
	CxGxTex l;
	Memory m;
	for (u32 n = 0; n < levels; n++)
	{
		cx_gx_tex_level(t, n, &l);
		rows += l.height;
	}
	if (!allocate(&m, rows * pitch))
		return false;
	G.textureBytes += m.bytes - e->mem.bytes;
	release(&e->mem);
	e->mem = m;
	e->w = t->width;
	e->h = t->height;
	e->pitch = pitch;
	e->levels = levels;
	rows = 0;
	for (u32 n = 0; n < levels; n++)
	{
		cx_gx_tex_level(t, n, &l);
		cx_gx_tex_decode(&l, (u32 *)m.at + rows * (pitch / 4), pitch / 4);
		rows += l.height;
	}
	__asm__ volatile("sync");
	rsxInvalidateTextureCache(G.ctx, GCM_INVALIDATE_TEXTURE);
	G.stats.uploads++;
	G.stats.textureTime += ticks() - start;
	return true;
}

static u64 texture_key(const CxGxTex *t)
{
	u64 k = ((u64)t->addr << 32) ^ ((u64)t->format << 24) ^ ((u64)t->width << 12) ^ t->height ^ ((u64)cx_gx_tex_levels(t) << 56);
	if (t->format >= 8 && t->format <= 10)
		k ^= (((u64)(uintptr_t)t->tlut + ((u64)cx_gx_tlut_hash(G.sys->gx, t->tlut) << 20)) * 0x9E3779B97F4A7C15ull) ^ ((u64)t->tlutFormat << 60);
	if (t->tmem)
		k ^= (u64)t->tmem * 0xC2B2AE3D27D4EB4Full;
	return k;
}

static Texture *find_texture(const CxGxTex *t)
{
	const u64 key = texture_key(t);
	Texture **b = &G.textures[(key ^ key >> 17 ^ key >> 37) % BUCKETS], *e = *b;
	while (e && e->key != key)
		e = e->next;
	if (!e)
	{
		if (G.textureBytes > MAX_TEXTURES)
			drop_textures(30);
		if (!(e = (Texture *)calloc(1, sizeof *e)))
			return NULL;
		if (!upload(e, t))
		{
			free(e);
			return NULL;
		}
		e->key = key;
		/* upload() may have dropped others from this list: read its head again. */
		e->next = *b;
		*b = e;
		G.textureCount++;
		e->hash = cx_gx_tex_hash(t);
		e->quick = cx_gx_tex_hash_quick(t, 64);
	}
	else if (e->checked != G.frame || e->inval != t->inval || e->gen != g_cxTexWriteGen)
	{
		/* Did the game change it? A look at a part of it, and now and then at more. */
		const u64 quick = cx_gx_tex_hash_quick(t, 64);
		bool changed = quick != e->quick;
		e->used = G.frame;
		if (!changed && (e->inval != t->inval || !((G.frame + (t->addr >> 5)) & 15) || e->gen != g_cxTexWriteGen))
			changed = cx_gx_tex_hash(t) != e->hash;
		if (changed && upload(e, t))
		{
			e->hash = cx_gx_tex_hash(t);
			e->quick = quick;
		}
	}
	e->checked = e->used = G.frame;
	e->inval = t->inval;
	e->gen = g_cxTexWriteGen;
	return e;
}

static void bind(u32 unit, u32 offset, u32 w, u32 h, u32 pitch, u32 levels, u32 sampler, float bias)
{
	Unit *u = &G.units[unit];
	/* sampler: wrap S, wrap T (2 bits each), magnify and minify smoothly, between levels (2 bits), lowest level */
	if (u->offset != offset || u->size[0] != w || u->size[1] != h)
	{
		gcmTexture t;
		memset(&t, 0, sizeof t);
		t.format = GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_LIN;
		t.mipmap = levels;
		t.dimension = GCM_TEXTURE_DIMS_2D;
		t.remap = GCM_TEXTURE_REMAP_MODE(GCM_TEXTURE_REMAP_ORDER_XYXY, GCM_TEXTURE_REMAP_COLOR_A, GCM_TEXTURE_REMAP_COLOR_R,
		                                 GCM_TEXTURE_REMAP_COLOR_G, GCM_TEXTURE_REMAP_COLOR_B, GCM_TEXTURE_REMAP_TYPE_REMAP,
		                                 GCM_TEXTURE_REMAP_TYPE_REMAP, GCM_TEXTURE_REMAP_TYPE_REMAP, GCM_TEXTURE_REMAP_TYPE_REMAP);
		t.width = w;
		t.height = h;
		t.depth = 1;
		t.location = GCM_LOCATION_RSX;
		t.pitch = pitch;
		t.offset = offset;
		rsxLoadTexture(G.ctx, unit, &t);
		u->offset = offset;
		u->size[0] = w;
		u->size[1] = h;
		u->sampler = ~0u;
	}
	sampler |= levels << 12 | ((u32)(s32)(bias * 32) & 0xFFF) << 16;
	if (u->sampler == sampler)
		return;
	u->sampler = sampler;
	static const u8 wrap[4] = { GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_REPEAT, GCM_TEXTURE_MIRRORED_REPEAT, GCM_TEXTURE_REPEAT };
	static const u8 small[2][3] = { { GCM_TEXTURE_NEAREST, GCM_TEXTURE_NEAREST_MIPMAP_NEAREST, GCM_TEXTURE_NEAREST_MIPMAP_LINEAR },
	                                { GCM_TEXTURE_LINEAR, GCM_TEXTURE_LINEAR_MIPMAP_NEAREST, GCM_TEXTURE_LINEAR_MIPMAP_LINEAR } };
	const u32 mip = levels > 1 ? sampler >> 6 & 3 : 0, low = mip ? sampler >> 8 & 15 : 0;
	rsxTextureControl(G.ctx, unit, GCM_TRUE, low << 8, (levels - 1) << 8, GCM_TEXTURE_MAX_ANISO_1);
	rsxTextureFilter(G.ctx, unit, mip ? (u32)(s32)(bias * 256) & 0x1FFF : 0, small[sampler >> 5 & 1][mip > 2 ? 0 : mip],
	                 sampler >> 4 & 1 ? GCM_TEXTURE_LINEAR : GCM_TEXTURE_NEAREST, GCM_TEXTURE_CONVOLUTION_QUINCUNX);
	rsxTextureWrapMode(G.ctx, unit, wrap[sampler & 3], wrap[sampler >> 2 & 3], GCM_TEXTURE_CLAMP_TO_EDGE, 0, GCM_TEXTURE_ZFUNC_NEVER, 0);
}

static Copy *find_copy(u32 address)
{
	Copy *best = NULL;
	for (u32 i = 0; i < COPIES; i++)
	{
		Copy *c = &G.copies[i];
		if (c->valid && c->address == address && (!best || (s32)(c->made - best->made) > 0))
			best = c;
	}
	return best;
}

static bool bind_textures(const CxGxPipe *p)
{
	for (u32 m = 0; m < 8; m++)
	{
		if (!(p->texUsed >> m & 1))
			continue;
		const CxGxTex *t = &p->tex[m];
		const u32 levels = cx_gx_tex_levels(t), low = (u32)t->minLod;
		const u32 sampler = (t->wrapS & 3) | (t->wrapT & 3) << 2 | (t->linear ? 16 : 0) | (t->minFilter >= 4 ? 32 : 0) |
		                    (t->minFilter & 3) << 6 | (low < levels ? low : levels - 1) << 8;
		Copy *c = t->tmem ? NULL : find_copy(t->addr);
		if (c)
		{
			c->used = G.frame;
			bind(m, c->mem.offset, c->w, c->h, c->pitch, 1, sampler & 0x3F, 0);
			continue;
		}
		const Texture *e = find_texture(t);
		if (!e)
			return false;
		bind(m, e->mem.offset, e->w, e->h, e->pitch, e->levels, sampler, t->lodBias);
	}
	return true;
}

/* ---- drawing ---- */

static void blending(const CxGxPipe *p)
{
	static const u16 from[8] = { GCM_ZERO, GCM_ONE, GCM_DST_COLOR, GCM_ONE_MINUS_DST_COLOR, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA,
	                             GCM_DST_ALPHA, GCM_ONE_MINUS_DST_ALPHA };
	static const u16 to[8] = { GCM_ZERO, GCM_ONE, GCM_SRC_COLOR, GCM_ONE_MINUS_SRC_COLOR, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA,
	                           GCM_DST_ALPHA, GCM_ONE_MINUS_DST_ALPHA };
	/* The bitwise operations, as near as blending gets: indexes into from[] and to[]. */
	static const u8 logicFrom[16] = { 0, 2, 1, 1, 2, 0, 3, 3, 8, 8, 3, 1, 8, 8, 3, 1 }, logicTo[16] = { 0, 0, 3, 0, 3, 1, 3, 1, 9, 2, 9, 9, 3, 1, 3, 1 };
	const u32 bm = p->blendMode, key = (bm & 0xFFE3) | p->dstAlphaOn << 16;
	bool on = false;
	u16 src = GCM_ONE, dst = GCM_ZERO, op = GCM_FUNC_ADD;
	if (key == G.blend)
		return;
	G.blend = key;
	if (bm & 1)
	{
		on = true;
		if (bm >> 11 & 1)
			op = GCM_FUNC_REVERSE_SUBTRACT, dst = GCM_ONE;
		else
			src = from[bm >> 8 & 7], dst = to[bm >> 5 & 7];
	}
	else if (bm >> 1 & 1)
	{
		const u32 l = bm >> 12 & 15, a = logicFrom[l], b = logicTo[l];
		on = l != 3;
		src = a == 8 ? (u16)GCM_ONE_MINUS_SRC_COLOR : from[a];
		dst = b == 9 ? (u16)GCM_ONE_MINUS_DST_COLOR : to[b];
	}
	rsxSetBlendEnable(G.ctx, on ? GCM_TRUE : GCM_FALSE);
	if (!on)
		return;
	const bool fixed = p->dstAlphaOn != 0;
	rsxSetBlendFunc(G.ctx, src, dst, fixed ? (p->dstAlphaOn == 1 ? GCM_ONE : GCM_ZERO) : src, fixed ? GCM_ZERO : dst);
	rsxSetBlendEquation(G.ctx, op, fixed ? GCM_FUNC_ADD : op);
}

static void depth_state(u32 z)
{
	z &= 0x1F;
	if (z == G.zMode)
		return;
	G.zMode = z;
	rsxSetDepthTestEnable(G.ctx, z & 1 ? GCM_TRUE : GCM_FALSE);
	rsxSetDepthFunc(G.ctx, GCM_NEVER + (z >> 1 & 7));
	rsxSetDepthWriteEnable(G.ctx, (z & 0x11) == 0x11 ? GCM_TRUE : GCM_FALSE);
}

static void cull_state(u32 cull)
{
	if (cull == G.cull)
		return;
	G.cull = cull;
	rsxSetCullFaceEnable(G.ctx, cull ? GCM_TRUE : GCM_FALSE);
	/* On a GameCube the front is clockwise: 1 leaves out the counterclockwise ones. */
	rsxSetCullFace(G.ctx, cull == 1 ? GCM_CULL_FRONT : cull == 2 ? GCM_CULL_BACK : GCM_CULL_ALL);
}

static void alpha_state(int func, u32 ref)
{
	const u32 key = func == 7 ? 7 : func | ref << 8;
	if (key == G.alpha)
		return;
	G.alpha = key;
	rsxSetAlphaTestEnable(G.ctx, func == 7 ? GCM_FALSE : GCM_TRUE);
	if (func != 7)
		rsxSetAlphaFunc(G.ctx, GCM_NEVER + func, ref);
}

static bool set_up(const CxGxPipe *p, u32 projected)
{
	const Program *q = find_program(p, projected);
	float consts[FP_MAX_CONSTS][4], size[8][2];
	if (!q || q->fp->overflow || !bind_textures(p))
		return false;
	for (int i = 0; i < 8; i++)
		size[i][0] = G.units[i].size[0], size[i][1] = G.units[i].size[1];
	for (u32 i = 0; i < q->fp->consts; i++)
		fp_constant(p, size, q->fp->at[i].id, consts[i]);
	/* The part of main memory it stands in is written again only once the RSX has passed this point. */
	if (q != G.program || G.programSegment != G.segment || memcmp(consts, G.consts, q->fp->consts * 16))
	{
		load_program(q->fp, consts);
		G.program = q;
		G.programSegment = G.segment;
		memcpy(G.consts, consts, q->fp->consts * 16);
	}
	alpha_state(q->fp->alphaFunc, (u32)p->alphaRef[q->fp->alphaWhich]);
	cull_state(p->cull);
	depth_state(p->zMode);
	blending(p);
	color_mask(p->blendMode >> 3 & 1, (p->blendMode >> 4 & 1) && p->pixelFmt == 1);
	const float *vp = &G.sys->gx->xff[XF_VIEWPORT];
	/* From -w..w to where the GameCube puts its -w..0. */
	const float zScale = vp[2] * (0.5f / 16777216.0f), zOffset = vp[5] * (1.0f / 16777216.0f) - zScale;
	if (zScale != G.zScale || zOffset != G.zOffset)
		viewport(CX_EFB_W, CX_EFB_H, G.zScale = zScale, G.zOffset = zOffset);
	return true;
}

static inline void copy_words(u32 *to, const void *from, u32 n)
{
	const u32 *f = (const u32 *)from;
	do *to++ = *f++; while (--n);
}

/* Sets the RSX up as the registers say. False: nothing is to be drawn. */
static bool begin(const CxGxPipe *p, u32 projected)
{
	const s32 left = p->scissor[0] < 0 ? 0 : p->scissor[0], top = p->scissor[1] < 0 ? 0 : p->scissor[1];
	const s32 right = p->scissor[2] >= CX_EFB_W ? (s32)CX_EFB_W : p->scissor[2] + 1, bottom = p->scissor[3] >= CX_EFB_H ? (s32)CX_EFB_H : p->scissor[3] + 1;
	if (!G.ready || right <= left || bottom <= top || p->cull == 3)
		return false;
	const float *vp = &G.sys->gx->xff[XF_VIEWPORT];
	G.stats.draws++;
	if (G.efb && G.serial == p->serial + 1 && G.projected == projected && G.drawnCopies == G.copyGen && G.drawnZ[0] == vp[2] && G.drawnZ[1] == vp[5])
		return true;
	draw_waiting();
	use_efb();
	scissor(left, top, right - left, bottom - top);
	G.serial = 0;
	if (!set_up(p, projected))
	{
		G.stats.skipped++;
		return false;
	}
	G.serial = p->serial + 1;
	G.projected = projected;
	G.drawnCopies = G.copyGen;
	G.drawnZ[0] = vp[2];
	G.drawnZ[1] = vp[5];
	return true;
}

/* Triangles that the engine has transformed. */
static void draw(void *, const CxGxPipe *p, const CxGxVertex *v, u32 count)
{
	const u32 coords = (p->genMode & 15) > 8 ? 8 : p->genMode & 15, layout = coords | ((p->genMode >> 4 & 7) > 1 ? 16 : 0), stride = stride_of(layout);
	u32 projected = 0;
	for (u32 k = 0; k < coords; k++)
		for (u32 i = 0; i < count; i++)
			if (v[i].tex[k][2] != 1.0f && v[i].tex[k][2] != 0.0f)
			{
				projected |= 1u << k;
				break;
			}
	VertexProgram *program = find_vertex_program(NULL, layout);
	if (!program || !begin(p, projected))
		return;
	const u32 most = G.vertexBytes / stride / 6 * 3;
	while (count)
	{
		const u32 n = count < most ? count : most;
		u32 at;
		u32 *to = (u32 *)room(n * stride, stride, &at);
		use_vertices(program, 0, false);
		if (G.count && (G.indexed || at / stride != G.first + G.count))
			draw_waiting();
		if (!G.count)
			G.first = at / stride;
		G.indexed = false;
		for (u32 i = 0; i < n; i++, v++)
		{
			((float *)to)[0] = v->pos[0];
			((float *)to)[1] = v->pos[1];
			((float *)to)[2] = 2 * v->pos[2] - v->pos[3];
			((float *)to)[3] = v->pos[3];
			copy_words(to + 4, v->col[0], 4);
			to += 8;
			if (layout & 16)
			{
				copy_words(to, v->col[1], 4);
				to += 4;
			}
			if (coords)
				copy_words(to, v->tex, 3 * coords);
			to += 3 * coords;
		}
		G.count += n;
		count -= n;
		G.stats.vertices += n;
	}
}

/* Makes ready for vertices as the game stores them. NULL: nothing is to be drawn. */
static VertexProgram *begin_vs(const CxGxPipe *p, const CxGxVsDraw *d)
{
	const bool changed = G.vsKey != d->key->hash || ((G.dirtyMisc | d->dirtyMisc) & 0x100);
	G.dirtyMtx |= d->dirtyMtx;
	G.dirtyNrm |= d->dirtyNrm;
	G.dirtyMisc |= d->dirtyMisc;
	if (changed)
	{
		G.vsKey = d->key->hash;
		G.vsProjected = vp_projected(d->key, d->consts);
	}
	VertexProgram *v = find_vertex_program(d->key, 0);
	return v && !v->vp->overflow && begin(p, G.vsProjected) ? v : NULL;
}

/* Vertices as the game stores them: the engine writes them and their indexes to the places that this returns, then
 * calls vs_end(). */
static float *vs_begin(void *, const CxGxPipe *p, const CxGxVsDraw *d, u16 **indexes, u32 *first)
{
	VertexProgram *v = begin_vs(p, d);
	if (!v)
		return NULL;
	const u32 bytes = d->count * v->stride;
	u32 at = (G.used + v->stride - 1) / v->stride * v->stride;
	if (bytes > G.vertexBytes || G.vertexBytes + 2 * d->indexCount > G.segmentBytes)
	{
		G.stats.skipped++;
		return NULL;
	}
	if (at + bytes > G.vertexBytes || G.vertexBytes + 2 * (G.usedIndexes + d->indexCount) > G.segmentBytes)
	{
		next_segment();
		at = 0;
	}
	u32 base = v == G.vertex && G.vertexSegment == G.segment && G.vertexBase <= at && G.vertexBase % v->stride == 0 ? G.vertexBase : at;
	if ((at - base) / v->stride + d->count > 0xFFFF)
		base = at;
	use_vertices(v, base, false);
	send_constants(d->consts);
	if (G.count && !G.indexed)
		draw_waiting();
	if (!G.count)
		G.first = G.usedIndexes;
	G.indexed = true;
	G.used = at;
	G.pendingBytes = v->stride;
	u8 *segment = G.io + G.segment * G.segmentBytes;
	*indexes = (u16 *)(segment + G.vertexBytes) + G.usedIndexes;
	*first = (at - base) / v->stride;
	return (float *)(segment + at);
}

static void vs_end(void *, u32 count, u32 indexes)
{
	G.used += count * G.pendingBytes;
	G.usedIndexes += indexes;
	G.count += indexes;
	G.stats.vertices += count;
}

/* Only after vs_begin() has returned nothing: the draw is left out. */
static void draw_vs(void *, const CxGxPipe *, const CxGxVsDraw *) {}

/* Display lists. The engine gives a list's vertices once, then says only which list to draw. */
static int list_store(void *, const float *v, u32 n, u32 stride, const u16 *indexes, u32 count, u32 handle[4])
{
	const u32 bytes = n * stride * 4;
	if (!G.ready || bytes > LIST_VERTICES / 3 || 2 * count > LIST_INDEXES / 3 || (!G.lists.at && !allocate(&G.lists, LIST_VERTICES + LIST_INDEXES)))
		return 0;
	if (G.listVertices + bytes > LIST_VERTICES || G.listIndexes + 2 * count > LIST_INDEXES)
	{
		/* Twice within three seconds: more than fits is in use, so keep what is there for a while. */
		if (G.listGen && G.frame - G.listsFull < 180)
			G.listsPaused = G.frame + 900;
		G.listsFull = G.frame;
		draw_waiting();
		wait_for(put_fence());
		rsxInvalidateVertexCache(G.ctx);
		G.vertexSegment = ~0u;
		G.listVertices = G.listIndexes = 0;
		G.listGen++;
	}
	handle[0] = G.listVertices;
	handle[1] = LIST_VERTICES + G.listIndexes;
	handle[2] = handle[3] = 0;
	memcpy((u8 *)G.lists.at + handle[0], v, bytes);
	memcpy((u8 *)G.lists.at + handle[1], indexes, 2 * count);
	__asm__ volatile("sync");
	G.listVertices = (G.listVertices + bytes + 127) & ~127u;
	G.listIndexes = (G.listIndexes + 2 * count + 127) & ~127u;
	return 1;
}

static u32 list_generation(void *) { return G.listGen; }
static int lists_paused(void *) { return (s32)(G.listsPaused - G.frame) > 0; }

static void list_draw(void *, const CxGxPipe *p, const CxGxVsDraw *d, const CxGxDlCached *c)
{
	VertexProgram *v = begin_vs(p, d);
	if (!v || v->stride != c->stride * 4)
		return;
	send_constants(d->consts);
	for (u32 k = 0; k < c->nChunks; k++)
	{
		const u32 end = k + 1 < c->nChunks ? c->chunkI[k + 1] : c->ni;
		use_vertices(v, c->handle[0] + c->chunkV[k] * v->stride, true);
		draw_waiting();
		rsxDrawIndexArray(G.ctx, GCM_TYPE_TRIANGLES, G.lists.offset + c->handle[1] + 2 * c->chunkI[k], end - c->chunkI[k], GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
		G.stats.batches++;
	}
	G.stats.lists++;
	G.stats.listVertices += c->nv;
}

/* ---- copies and clears ---- */

static const FpProgram *copy_program(u32 format, u32 intensity, u32 depth)
{
	const u32 i = (format & 15) | (depth ? 16 : 0);
	static u8 made[COPY_PROGRAMS];
	const u8 want = 1 + (intensity ? 1 : 0);
	if (!G.copyPrograms[i])
	{
		G.copyPrograms[i] = (FpProgram *)malloc(offsetof(FpProgram, code) + 16 * 16);
		made[i] = 0;
	}
	if (G.copyPrograms[i] && made[i] != want)
	{
		static FpProgram f;
		fp_copy(&f, format, intensity, depth);
		memcpy(G.copyPrograms[i], &f, offsetof(FpProgram, code) + f.blocks * 16);
		made[i] = want;
	}
	return G.copyPrograms[i];
}

static bool copy_to(Copy *c, const CxGxCopy *k, u32 w, u32 h, u32 format, u32 intensity, u32 depth)
{
	const u32 pitch = (w * 4 + 63) & ~63u;
	const FpProgram *f = copy_program(format, intensity, depth);
	u32 at;
	if (!f)
		return false;
	if (c->mem.at && (c->w != w || c->h != h))
		release(&c->mem);
	if (!c->mem.at && !allocate(&c->mem, pitch * h))
	{
		c->valid = false;
		return false;
	}
	c->w = w;
	c->h = h;
	c->pitch = pitch;
	surface(c->mem.offset, pitch, w, h);
	G.efb = false;
	viewport(w, h, 0.5f, 0.5f);
	scissor(0, 0, w, h);
	color_mask(1, 1);
	depth_state(0);
	cull_state(0);
	alpha_state(7, 0);
	rsxSetBlendEnable(G.ctx, GCM_FALSE);
	G.blend = ~0u;
	/* Half size: each new pixel lies between four old ones, so reading smoothly gives their average. */
	rsxInvalidateTextureCache(G.ctx, GCM_INVALIDATE_TEXTURE);
	bind(0, depth ? G.depth.offset : G.color.offset, CX_EFB_W, CX_EFB_H, EFB_PITCH, 1, k->half && !depth ? 0x30 : 0, 0);
	load_program(f, NULL);
	G.program = NULL;
	const float l = k->x / (float)CX_EFB_W, t = k->y / (float)CX_EFB_H, r = (k->x + k->w) / (float)CX_EFB_W, b = (k->y + k->h) / (float)CX_EFB_H;
	const float corner[6][4] = { { -1, 1, l, t }, { 1, 1, r, t }, { -1, -1, l, b }, { -1, -1, l, b }, { 1, 1, r, t }, { 1, -1, r, b } };
	VertexProgram *program = find_vertex_program(NULL, 1);
	if (!program)
		return false;
	float *to = (float *)room(6 * stride_of(1), stride_of(1), &at);
	use_vertices(program, 0, false);
	for (int i = 0; i < 6; i++, to += 11)
	{
		to[0] = corner[i][0], to[1] = corner[i][1], to[2] = 0, to[3] = 1;
		to[4] = to[5] = to[6] = to[7] = 1;
		to[8] = corner[i][2], to[9] = corner[i][3], to[10] = 1;
	}
	rsxDrawVertexArray(G.ctx, GCM_TYPE_TRIANGLES, at / stride_of(1), 6);
	rsxInvalidateTextureCache(G.ctx, GCM_INVALIDATE_TEXTURE);
	G.serial = 0;
	G.copyGen++;
	c->made = ++G.copyCount;
	c->used = G.frame;
	c->address = k->dest;
	c->end = k->dest + k->stride * k->h;
	c->valid = true;
	return true;
}

static Copy *slot(Copy *list, u32 n, u32 address)
{
	Copy *best = &list[0];
	for (u32 i = 0; i < n; i++)
	{
		if (list[i].valid && list[i].address == address)
			return &list[i];
		if (best->valid && (!list[i].valid || (s32)(list[i].made - best->made) < 0))
			best = &list[i];
	}
	return best;
}

static void clear(const CxGxCopy *c)
{
	u32 what = 0;
	use_efb();
	scissor(c->x, c->y, c->w, c->h);
	color_mask(1, 1);
	if (c->colorUpdate)
		what |= GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B;
	if (c->alphaUpdate)
		what |= GCM_CLEAR_A;
	if (c->zUpdate)
	{
		what |= GCM_CLEAR_Z;
		rsxSetDepthWriteEnable(G.ctx, GCM_TRUE);
		G.zMode = ~0u;
	}
	rsxSetClearColor(G.ctx, c->clearColor);
	rsxSetClearDepthStencil(G.ctx, c->clearZ << 8);
	if (what)
		rsxClearSurface(G.ctx, what);
	G.serial = 0;
}

static void copy(void *, const CxGxCopy *c)
{
	if (!G.ready || !c->w || !c->h || c->x + c->w > CX_EFB_W || c->y + c->h > CX_EFB_H)
		return;
	draw_waiting();
	open_state();
	if (c->toXfb)
	{
		if (!c->drop)
		{
			copy_to(slot(G.screens, SCREENS, c->dest), c, c->w, c->h, 4, 0, 0);
			G.stats.screens++;
		}
		G.frame++;
		collect(false);
		if (!(G.frame & 63))
		{
			drop_textures(600);
			for (u32 i = 0; i < COPIES; i++)
				if (G.copies[i].valid && G.frame - G.copies[i].used > 120)
				{
					G.copies[i].valid = false;
					release(&G.copies[i].mem);
				}
		}
	}
	else
	{
		const u32 w = c->half ? c->w / 2 : c->w, h = c->half ? c->h / 2 : c->h;
		copy_to(slot(G.copies, COPIES, c->dest), c, w ? w : 1, h ? h : 1, c->format, c->intensity, c->depth);
		G.stats.copies++;
	}
	if (c->clear)
		clear(c);
}

/* ---- for libretro.cpp ---- */

CxGxBackend *rsx_gx_backend(void)
{
	memset(&G.backend, 0, sizeof G.backend);
	G.backend.draw = draw;
	G.backend.copy = copy;
	G.backend.drawVs = draw_vs;
	G.backend.vsBegin = vs_begin;
	G.backend.vsEnd = vs_end;
	G.backend.dlStore = list_store;
	G.backend.dlDraw = list_draw;
	G.backend.dlGen = list_generation;
	G.backend.dlPaused = lists_paused;
	return &G.backend;
}

bool rsx_gx_attach(void *context, void *io, u32 bytes, CxSystem *s)
{
	const uintptr_t at = ((uintptr_t)io + 0xFFFF) & ~(uintptr_t)0xFFFF;
	const u32 lost = (u32)(at - (uintptr_t)io);
	if (bytes < lost + (2u << 20))
		return false;
	G.ctx = (gcmContextData *)context;
	G.sys = s;
	G.io = (u8 *)at;
	G.segmentBytes = (bytes - lost) / SEGMENTS & ~127u;
	G.vertexBytes = G.segmentBytes / 8 * 7 & ~127u;
	G.segment = G.used = G.usedIndexes = G.count = 0;
	if (gcmAddressToOffset(G.io, &G.ioOffset))
		return false;
	G.fence = 0;
	memset(G.fences, 0, sizeof G.fences);
	*(volatile u32 *)gcmGetLabelAddress(LABEL) = 0;
	G.open = false;
	unknown_state();
	if (!allocate(&G.color, EFB_PITCH * CX_EFB_H) || !allocate(&G.depth, EFB_PITCH * CX_EFB_H))
		return false;
	G.ready = true;
	/* Whatever stood in that memory must not show. */
	CxGxCopy c;
	memset(&c, 0, sizeof c);
	c.w = CX_EFB_W;
	c.h = CX_EFB_H;
	c.clearColor = 0xFF000000u;
	c.clearZ = 0xFFFFFF;
	c.colorUpdate = c.alphaUpdate = c.zUpdate = 1;
	clear(&c);
	say("drawing on the RSX; %u KB of main memory for vertices and programs", (unsigned)(G.segmentBytes * SEGMENTS >> 10));
	return true;
}

void rsx_gx_detach(void)
{
	if (!G.ctx)
		return;
	draw_waiting();
	G.ready = false;
	drop_textures(0);
	G.frame += 2;
	drop_textures(0);
	for (u32 i = 0; i < COPIES; i++)
		release(&G.copies[i].mem);
	for (u32 i = 0; i < SCREENS; i++)
		release(&G.screens[i].mem);
	release(&G.lists);
	release(&G.color);
	release(&G.depth);
	wait_for(put_fence());
	collect(true);
	for (u32 b = 0; b < BUCKETS; b++)
		while (Program *p = G.programs[b])
		{
			G.programs[b] = p->next;
			free(p->fp);
			free(p);
		}
	for (u32 b = 0; b < BUCKETS; b++)
		while (VertexProgram *v = G.vertexPrograms[b])
		{
			G.vertexPrograms[b] = v->next;
			free(v->vp);
			free(v);
		}
	for (u32 i = 0; i < COPY_PROGRAMS; i++)
		free(G.copyPrograms[i]);
	memset(&G, 0, sizeof G);
}

void rsx_gx_begin(void) { G.open = false; }

void rsx_gx_end(void)
{
	if (!G.ready)
		return;
	draw_waiting();
	if (G.open)
	{
		alpha_state(7, 0);
		put_fence();
	}
	G.open = false;
	rsxFlushBuffer(G.ctx);
}

bool rsx_gx_picture(u32 address, u32 *offset, u32 *pitch, u32 *w, u32 *h, u32 *number)
{
	const Copy *best = NULL;
	for (u32 i = 0; i < SCREENS; i++)
	{
		const Copy *c = &G.screens[i];
		if (c->valid && address >= c->address && address < c->end && (!best || (s32)(c->made - best->made) > 0))
			best = c;
	}
	if (!G.ready || !best)
		return false;
	*offset = best->mem.offset;
	*pitch = best->pitch;
	*w = best->w;
	*h = best->h;
	*number = best->made;
	return true;
}

void rsx_gx_stats(RsxGxStats *out)
{
	*out = G.stats;
	out->textureKb = G.textureBytes >> 10;
	out->textures = G.textureCount;
	memset(&G.stats, 0, sizeof G.stats);
}
