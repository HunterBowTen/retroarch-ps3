/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Compares the RSX vertex programs of src/gamecube-core/rsx_vertex.cpp with the engine's own transform: the same
 * random triangles go through both, with an interpreter for the RSX's instructions here. Runs on the Mac; needs the
 * engine built for it: scripts/gamecube-core-test.sh.
 *
 *   vertex [draws]
 */
#include "rsx_vertex.h"
#include "hw/cx_hw.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The compressed disc formats need libraries that this test does without. */
struct CxFile;
struct CxDisc *cx_gcz_open(CxFile *, const u8 *, u32, char *, size_t) { return NULL; }
struct CxDisc *cx_rvz_open(CxFile *, const u8 *, u32, char *, size_t) { return NULL; }
struct CxDisc *cx_wia_open(CxFile *, const u8 *, u32, char *, size_t) { return NULL; }

static CxSystem *sys;
static CxGxVertex want[256];
static u32 want_count, longest;
static u32 bad, toolong;

static u32 rnd(void)
{
	static u64 s = 88172645463325252ull;
	s ^= s << 13; s ^= s >> 7; s ^= s << 17;
	return (u32)(s >> 16);
}
static float rf(float from, float to) { return from + (to - from) * (rnd() & 0xFFFFFF) / 16777215.0f; }

/* ---- the RSX's vertex processor ---- */

struct Result { float out[16][4]; };
static u32 unwritten;

static void run(const VpProgram *p, const float (*in)[4], const float (*c)[4], Result *res)
{
	float t[64][4];
	int a0[4] = { 0, 0, 0, 0 };
	u8 written[64];
	memset(t, 0, sizeof t);
	memset(written, 0, sizeof written);
	memset(res, 0, sizeof *res);
	for (u32 pc = 0; pc < p->count; pc++)
	{
		const u32 *w = p->code[pc];
		const u32 vec = w[1] >> 22 & 31, sca = w[1] >> 27, src[3] = { (w[1] & 0xFF) << 9 | w[2] >> 23, w[2] >> 6 & 0x1FFFF, (w[2] & 63) << 11 | w[3] >> 21 };
		float s[3][4], r[4] = { 0, 0, 0, 0 };
		static const u8 use_vec[32] = { 0, 1, 3, 5, 7, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 3 };
		const u32 use = vec ? use_vec[vec] : 4;
		for (int i = 0; i < 3; i++)
		{
			const float *from;
			static const float zero[4] = { 0, 0, 0, 0 };
			if ((src[i] & 3) == 1)
			{
				from = t[src[i] >> 2 & 63];
				if (use >> i & 1)
				{
					const u32 mask = vec ? w[3] >> 13 & 15 : 8;
					for (int k = 0; k < 4; k++)
						if ((vec >= 5 && vec <= 7 ? (vec == 5 ? k < 3 : 1) : mask >> (3 - k) & 1) &&
						    !(written[src[i] >> 2 & 63] >> (src[i] >> (14 - 2 * k) & 3) & 1))
							unwritten++;
				}
			}
			else if ((src[i] & 3) == 2)
				from = in[w[1] >> 8 & 15];
			else
			{
				const int at = (int)(w[1] >> 12 & 0x1FF) + (w[3] & 2 ? a0[w[0] & 3] : 0);
				from = at < 0 || at >= VP_CONSTS + VP_OWN_CONSTS ? zero : c[at];
			}
			for (int k = 0; k < 4; k++)
				s[i][k] = from[src[i] >> (14 - 2 * k) & 3] * (src[i] >> 16 & 1 ? -1 : 1);
		}
		float d = 0;
		if (vec && sca)
			printf("two operations at once: not expected\n"), exit(1);
		for (int k = 0; k < 4; k++)
			switch (vec)
			{
			case 0: r[k] = sca == 2 ? 1 / s[2][0] : sca == 4 ? 1 / sqrtf(fabsf(s[2][0])) : NAN; break;
			case 1: r[k] = s[0][k]; break;
			case 2: r[k] = s[0][k] * s[1][k]; break;
			case 3: r[k] = s[0][k] + s[2][k]; break;
			case 4: r[k] = s[0][k] * s[1][k] + s[2][k]; break;
			case 5: case 7: d += k == 3 && vec == 5 ? 0 : s[0][k] * s[1][k]; break;
			case 9: r[k] = s[0][k] < s[1][k] ? s[0][k] : s[1][k]; break;
			case 10: r[k] = s[0][k] > s[1][k] ? s[0][k] : s[1][k]; break;
			case 11: r[k] = s[0][k] < s[1][k]; break;
			case 12: r[k] = s[0][k] >= s[1][k]; break;
			case 13: case 15: r[k] = floorf(s[0][k]); break;
			case 16: r[k] = s[0][k] == s[1][k]; break;
			default: printf("instruction %u: not expected\n", vec); exit(1);
			}
		if (vec == 5 || vec == 7)
			r[0] = r[1] = r[2] = r[3] = d;
		const u32 mask = vec ? w[3] >> 13 & 15 : w[3] >> 17 & 15, dest = w[3] >> 2 & 31, reg = vec ? w[0] >> 15 & 63 : w[3] >> 7 & 63;
		for (int k = 0; k < 4; k++)
			if (mask >> (3 - k) & 1)
			{
				if (vec == 13)
					a0[k] = (int)r[k];
				else if (dest != 31)
					res->out[dest][k] = r[k];
				else
				{
					t[reg][k] = r[k];
					written[reg] |= 1u << k;
					if (reg >= p->regs)
						printf("register %u of %u\n", reg, p->regs), exit(1);
				}
			}
		if ((w[3] & 1) != (pc + 1 == p->count))
			printf("the end stands at the wrong place\n"), exit(1);
	}
}

/* ---- both ways ---- */

static void draw(void *, const CxGxPipe *, const CxGxVertex *v, u32 n)
{
	want_count = n;
	memcpy(want, v, n * sizeof *v);
}

static bool off(float a, float b, float slack) { return !(fabsf(a - b) <= slack + 2e-4f * (fabsf(a) + fabsf(b))) && !(isnan(a) && isnan(b)); }

static void draw_vs(void *, const CxGxPipe *, const CxGxVsDraw *d)
{
	static VpProgram p;
	float c[VP_CONSTS + VP_OWN_CONSTS][4];
	u8 attribute[16];
	const u32 n = vp_attributes(d->key->inputs, attribute), stride = cx_gx_vs_stride(d->key->inputs) / 4;
	memcpy(c, d->consts, VP_CONSTS * 16);
	memcpy(c + VP_CONSTS, vp_own_consts, sizeof vp_own_consts);
	vp_build(&p, d->key);
	const u32 projected = vp_projected(d->key, d->consts);
	if (p.count > longest)
		longest = p.count;
	if (p.overflow)
	{
		toolong++;
		return;
	}
	if (n * 4 != stride || d->indexCount != want_count)
		printf("another number of vertices: %u, %u\n", d->indexCount, want_count), exit(1);
	for (u32 i = 0; i < d->indexCount; i++)
	{
		float in[16][4];
		Result r;
		memset(in, 0, sizeof in);
		for (u32 e = 0; e < n; e++)
			memcpy(in[attribute[e]], d->vertices + d->indices[i] * stride + 4 * e, 16);
		run(&p, in, c, &r);
		const CxGxVertex *v = &want[i];
		const float size = fabsf(v->pos[0]) + fabsf(v->pos[1]) + fabsf(v->pos[3]);
		int where = 0;
		if (off(r.out[0][0], v->pos[0], 1e-3f * size) || off(r.out[0][1], v->pos[1], 1e-3f * size) || off(r.out[0][3], v->pos[3], 1e-3f * size) ||
		    off(r.out[0][2], 2 * v->pos[2] - v->pos[3], 1e-3f * size))
			where = 1;
		for (int ch = 0; ch < 2; ch++)
			for (int k = 0; k < 4; k++)
				if (off(r.out[1 + ch][k], v->col[ch][k], 6 / 255.0f))
					where = 2 + ch;
		for (u32 k = 0; k < d->key->numTexGen; k++)
		{
			const float *g = r.out[7 + k], *w = v->tex[k];
			if (!(projected >> k & 1) && fabsf(w[2] - 1) > 1e-5f)
				where = 20 + k;
			if (w[2] != 0 && (off(g[0], w[0], 2e-2f) || off(g[1], w[1], 2e-2f) || off(g[2], w[2], 2e-2f)))
				where = 10 + k;
		}
		if (where && bad++ < 12)
		{
			printf("differs at %d (inputs %x, colour %x %x alpha %x %x, texture %x dual %u):\n", where, d->key->inputs, d->key->color[0], d->key->color[1],
			       d->key->alpha[0], d->key->alpha[1], where >= 10 ? d->key->texInfo[where % 10] : 0, d->key->dualTex);
			const float *a = where == 1 ? r.out[0] : where < 10 ? r.out[where - 1] : r.out[7 + where % 10], *b = where == 1 ? v->pos : where < 10 ? v->col[where - 2] : v->tex[where % 10];
			printf("  program %g %g %g %g, engine %g %g %g %g\n", a[0], a[1], a[2], a[3], b[0], b[1], b[2], where < 10 ? b[3] : 0.0f);
		}
		if (where)
			break;
	}
}

static void xf(u32 addr, u32 v)
{
	u8 b[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v };
	cx_gx_xf_load(sys, addr, 1, b);
}
static void xff(u32 addr, float f)
{
	u32 v;
	memcpy(&v, &f, 4);
	xf(addr, v);
}

int main(int argc, char **argv)
{
	const u32 draws = argc > 1 ? atoi(argv[1]) : 20000;
	extern int g_cxGxQuadsVs;
	static CxGxBackend be;
	sys = (CxSystem *)calloc(1, sizeof *sys);
	if (cx_system_init(sys))
		return 1;
	sys->softGpu = 0;
	sys->gxBackend = &be;
	be.draw = draw;
	g_cxGxQuadsVs = 0;
	for (u32 n = 0; n < draws; n++)
	{
		u8 data[4096], *p = data;
		CxGPU *g = &sys->gpu;
		/* what the vertices hold: all as floats but the colours, straight in the data */
		const u32 normal = rnd() & 1, colors = rnd() % 3, texs = rnd() % 5, posIdx = !(rnd() & 3), texIdx = rnd() & 15 ? 0 : 1, verts = 3 * (1 + rnd() % 4);
		g->vcdLo = posIdx | (texIdx ? 0x1FE : 0) | 1 << 9 | normal << 11 | (colors > 0) << 13 | (colors > 1) << 15;
		g->vcdHi = 0;
		for (u32 i = 0; i < texs; i++)
			g->vcdHi |= 1u << (2 * i);
		const bool shorts = rnd() & 1;  /* positions as whole numbers with 6 bits after the point */
		g->vat[0][0] = 1 | (shorts ? 3u << 1 | 6u << 4 : 4u << 1) | 4u << 10 | 5u << 14 | 5u << 18 | 1u << 21 | 4u << 22;
		g->vat[0][1] = 1 | 4u << 1 | 1u << 9 | 4u << 10 | 1u << 18 | 4u << 19 | 1u << 27 | 4u << 28;
		g->vat[0][2] = 0;
		for (u32 i = 0; i < 64; i++)
			for (u32 k = 0; k < 4; k++)
				xff(4 * i + k, k == 3 ? rf(-4, 4) : rf(-1.5f, 1.5f));
		for (u32 i = 0; i < 96; i++)
			xff(0x400 + i, rf(-1, 1));
		for (u32 i = 0; i < 256; i++)
			xff(0x500 + i, rf(-1, 1));
		if (rnd() & 1)  /* second texture matrices that leave the third component alone */
			for (u32 i = 0; i < 64; i += 4)
				for (u32 k = 0; k < 4; k++)
					xff(0x500 + 4 * (i + 2) + k, k == 2 ? 1 : 0);
		for (u32 i = 0; i < 8; i++)
		{
			const u32 b = 0x600 + 16 * i;
			xf(b + 3, rnd());
			for (u32 k = 4; k < 10; k++)
				xff(b + k, rnd() & 7 ? rf(0.1f, 1.5f) : 0);
			for (u32 k = 10; k < 16; k++)
				xff(b + k, rf(-8, 8));
		}
		xf(0x1009, 2);
		for (u32 i = 0; i < 2; i++)
		{
			xf(0x100A + i, rnd());
			xf(0x100C + i, rnd());
			const u32 c = (rnd() & 0x7843) | (rnd() & 0x3C) | (rnd() % 3) << 7 | (rnd() & 3) << 9;
			xf(0x100E + i, c);
			xf(0x1010 + i, rnd() & 1 ? c ^ (rnd() & 0x41) : (rnd() & 0x7843) | (rnd() & 0x3C) | (rnd() % 3) << 7 | (rnd() & 3) << 9);
		}
		xf(0x1012, rnd() & 1);
		xf(0x1018, 3 * (rnd() % 10) | (3 * (rnd() % 10)) << 6 | (3 * (rnd() % 10)) << 12 | (3 * (rnd() % 10)) << 18 | (3 * (rnd() % 10)) << 24);
		xf(0x1019, 3 * (rnd() % 10) | (3 * (rnd() % 10)) << 6 | (3 * (rnd() % 10)) << 12 | (3 * (rnd() % 10)) << 18);
		xff(0x101A, 320); xff(0x101B, -224); xff(0x101C, 16777215); xff(0x101D, 662); xff(0x101E, 566); xff(0x101F, 16777215);
		for (u32 i = 0; i < 6; i++)
			xff(0x1020 + i, rf(-2, 2));
		xf(0x1026, rnd() & 1);
		const u32 gens = rnd() % 9;
		xf(0x103F, gens);
		for (u32 i = 0; i < 8; i++)
		{
			const u32 kind = rnd() % 8, type = kind == 0 ? 1 : kind == 1 ? 2 : 0, r = rnd() % 5, row = r == 0 ? 0 : r == 1 && normal ? 1 : 5 + rnd() % 8;
			xf(0x1040 + i, (rnd() & 1) << 1 | (row < 5 ? (rnd() & 1) << 2 : 0) | type << 4 | row << 7 | (rnd() & 7) << 12);
			xf(0x1050 + i, (4 * (rnd() % 15)) | (rnd() & 1) << 8);
		}
		g->bpRegs[0x59] = 171 | 171 << 10;
		g->bpGen++;
		const auto f = [&](float x) { u32 v; memcpy(&v, &x, 4); *p++ = v >> 24; *p++ = v >> 16; *p++ = v >> 8; *p++ = v; };
		for (u32 v = 0; v < verts; v++)
		{
			if (posIdx)
				*p++ = 3 * (rnd() % 10);
			for (u32 i = 0; i < 8 * texIdx; i++)
				*p++ = 3 * (rnd() % 10);
			for (u32 i = 0; i < 3; i++)
				if (shorts)
				{
					*p++ = rnd();
					*p++ = rnd();
				}
				else
					f(rf(-10, 10));
			for (u32 i = 0; i < 3 * normal; i++)
				f(rf(-1, 1));
			for (u32 i = 0; i < 4 * colors; i++)
				*p++ = rnd();
			for (u32 i = 0; i < 2 * texs; i++)
				f(rf(-3, 3));
		}
		be.drawVs = NULL;
		want_count = 0;
		cx_gx_hw_draw(sys, 0x90, data, verts);
		be.drawVs = draw_vs;
		cx_gx_hw_draw(sys, 0x90, data, verts);
	}
	printf("%u of %u draws differ; %u not compared, too long; longest program %u instructions; %u reads of registers never written\n", bad, draws, toolong, longest, unwritten);
	return bad != 0 || unwritten != 0;
}
