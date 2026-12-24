/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp.
 *
 * Vertex programs for the RSX (NV40 instructions), one for each CxGxVsKey. They follow cx_gx_vs_source(), which writes
 * the same thing as HLSL for the Xbox 360, and use its constants:
 *
 *   0..63   position and texture matrices, a row each     164..167  projection, viewport
 *   64..95  normal matrices                               168..170  numbers of the matrices in use
 *   96..135 eight lights: colour, cosine attenuation,     176..203  what turns the stored vertex numbers into the
 *           distance attenuation, position, direction               real ones: add, then multiply; a pair each
 *   136..159 second texture matrices
 *   160..163 material and ambient colours
 *
 * An instruction can read one constant and one vertex attribute; "relative" constants are counted from an address
 * register. The colours are not rounded to whole numbers as on a GameCube, which can make a difference of 1 or 2.
 */
#include "rsx_vertex.h"
#include <string.h>

const float vp_own_consts[VP_OWN_CONSTS][4] = { { 0, 1, 0.5f, 1e-20f }, { 32, 1 / 32.0f, 2, 1 } };

namespace {

enum { TEMP = 1, INPUT = 2, CONST = 3 };
enum { X = 8, Y = 4, Z = 2, W = 1, XY = 12, XYZ = 14, XYZW = 15 };
enum { MOV = 1, MUL, ADD, MAD, DP3, DPH, DP4, DST, MIN, MAX, SLT, SGE, ARL, FRC, FLR, SEQ };
enum { RCP = 2, RSQ = 4 };
enum { O_POS = 0, O_COL0 = 1, O_COL1 = 2, O_TEX = 7 };
enum { C_MTX = 0, C_NRM = 64, C_LIGHT = 96, C_POST = 136, C_MAT = 160, C_AMB = 162, C_PROJ = 164, C_CLIP = 166, C_IDX = 168, C_DEC = 176, C_OWN = VP_CONSTS };
/* Temporary registers. */
enum { R_POS = 0, R_EYE, R_NRM, R_CLIP, R_COL0, R_COL1, R_A, R_B, R_TEX0, R_OUT0 = 16, R_OUT1, R_SUM, R_DIR, R_ATT, R_MAT, R_AMB, R_LT, R_RAW, R_IN0 };

struct Src
{
	u32 type, index, swz;
	bool neg, rel;
	u32 comp;   /* of the address register */
};
const u32 SAME = 0x1B;  /* x y z w */

struct Gen
{
	VpProgram *p;

	static u32 word(const Src &s) { return s.type | (s.type == TEMP ? s.index << 2 : 0) | s.swz << 8 | (s.neg ? 1u << 16 : 0); }

	void put(bool scalar, u32 op, bool output, u32 dst, u32 mask, Src a, Src b, Src c, bool address = false)
	{
		if (p->count == VP_MAX)
		{
			p->overflow = true;
			return;
		}
		u32 *w = p->code[p->count++];
		const Src *all[3] = { &a, &b, &c };
		w[0] = 0x1C6C;
		w[1] = scalar ? op << 27 : op << 22;
		w[3] = 0;
		for (int i = 0; i < 3; i++)
		{
			const Src &s = *all[i];
			if (s.type == CONST)
			{
				w[1] = (w[1] & ~(0x1FFu << 12)) | s.index << 12;
				if (s.rel)
				{
					w[3] |= 2;
					w[0] |= s.comp;
				}
			}
			else if (s.type == INPUT && s.index != ~0u)
			{
				w[1] |= s.index << 8;
				p->inputs |= 1u << s.index;
			}
		}
		const u32 wa = word(a), wb = word(b), wc = word(c);
		w[1] |= wa >> 9;
		w[2] = wa << 23 | wb << 6 | wc >> 11;
		w[3] |= (wc & 0x7FF) << 21 | mask << (scalar ? 17 : 13);
		if (output)
		{
			w[0] |= 0x3F << 15 | (scalar ? 0 : 1u << 30);
			w[3] |= 0x3F << 7 | dst << 2 | (scalar ? 1u << 12 : 0);
		}
		else
		{
			w[0] |= (scalar ? 0x3F : dst) << 15;
			w[3] |= (scalar ? dst : 0x3F) << 7 | 31 << 2;
			if (!address && dst >= p->regs)
				p->regs = dst + 1;
		}
	}
	static Src none(void) { Src s = { INPUT, ~0u, SAME, false, false, 0 }; return s; }

	void mov(u32 d, u32 m, Src a) { put(false, MOV, false, d, m, a, none(), none()); }
	void out(u32 d, u32 m, Src a) { put(false, MOV, true, d, m, a, none(), none()); }
	void add(u32 d, u32 m, Src a, Src b) { put(false, ADD, false, d, m, a, none(), b); }
	void mad(u32 d, u32 m, Src a, Src b, Src c) { put(false, MAD, false, d, m, a, b, c); }
	void two(u32 op, u32 d, u32 m, Src a, Src b) { put(false, op, false, d, m, a, b, none()); }
	void one(u32 op, u32 d, u32 m, Src a) { put(false, op, false, d, m, a, none(), none()); }
	void sca(u32 op, u32 d, u32 m, Src a) { put(true, op, false, d, m, none(), none(), a); }
	void address(u32 m, Src a) { put(false, ARL, false, 0, m, a, none(), none(), true); }
};

Src t(u32 i, u32 swz = SAME) { Src s = { TEMP, i, swz, false, false, 0 }; return s; }
Src c(u32 i, u32 swz = SAME) { Src s = { CONST, i, swz, false, false, 0 }; return s; }
Src in(u32 i) { Src s = { INPUT, i, SAME, false, false, 0 }; return s; }
Src rel(u32 comp, u32 i) { Src s = { CONST, i, SAME, false, true, comp }; return s; }
Src neg(Src s) { s.neg = !s.neg; return s; }
u32 swz(u32 x, u32 y, u32 z, u32 w) { return x << 6 | y << 4 | z << 2 | w; }
u32 all(u32 k) { return k * 0x55; }

const Src ZERO = { CONST, C_OWN, 0x00, false, false, 0 }, ONE = { CONST, C_OWN, 0x55, false, false, 0 }, HALF = { CONST, C_OWN, 0xAA, false, false, 0 },
          TINY = { CONST, C_OWN, 0xFF, false, false, 0 };

/* d = v / |v|; nothing stays nothing */
void normalize(Gen &g, u32 d, u32 from)
{
	g.two(DP3, R_B, W, t(from), t(from));
	g.two(MAX, R_B, W, t(R_B), TINY);
	g.sca(RSQ, R_B, W, t(R_B, all(3)));
	g.two(MUL, d, XYZ, t(from), t(R_B, all(3)));
}

/* R_ATT.x = max(an, 0) / ad, or 1 where ad is 0 and an is not; an in R_A.x, ad in R_A.y */
void attenuation(Gen &g)
{
	g.two(MAX, R_A, X, t(R_A), ZERO);
	g.two(SEQ, R_A, Z, t(R_A, all(1)), ZERO);
	g.add(R_A, Y, t(R_A), t(R_A, all(2)));
	g.two(SLT, R_A, W, ZERO, t(R_A, all(0)));
	g.add(R_A, W, t(R_A), neg(t(R_A, all(0))));
	g.mad(R_A, X, t(R_A, all(2)), t(R_A, all(3)), t(R_A));
	g.sca(RCP, R_A, Y, t(R_A, all(1)));
	g.two(MUL, R_ATT, X, t(R_A), t(R_A, all(1)));
}

/* The light that falls on the vertex: R_SUM, all four components. */
void light(Gen &g, u32 ctrl)
{
	const u32 mask = (ctrl >> 2 & 15) | (ctrl >> 11 & 15) << 4, diff = ctrl >> 7 & 3, attnf = ctrl >> 9 & 3;
	g.mov(R_SUM, XYZW, t(R_AMB));
	for (u32 i = 0; i < 8; i++)
	{
		const u32 l = C_LIGHT + 5 * i;
		if (!(mask >> i & 1))
			continue;
		const bool direction = attnf == 3 || attnf == 1 || diff;
		if (direction)
		{
			g.add(R_DIR, XYZ, c(l + 3), neg(t(R_EYE)));
			g.two(DP3, R_DIR, W, t(R_DIR), t(R_DIR));          /* the distance squared */
			g.two(MAX, R_B, X, t(R_DIR, all(3)), TINY);
			g.sca(RSQ, R_B, X, t(R_B));
			g.two(MUL, R_B, Z, t(R_DIR, all(3)), t(R_B, all(0)));  /* the distance */
			g.two(MUL, R_DIR, XYZ, t(R_DIR), t(R_B, all(0)));
		}
		if (attnf == 3)
		{
			g.mov(R_LT, X, ONE);
			g.two(DP3, R_LT, Y, t(R_DIR), c(l + 4));
			g.two(MAX, R_LT, Y, t(R_LT), ZERO);
			g.two(MUL, R_LT, Z, t(R_LT, all(1)), t(R_LT, all(1)));
			g.two(DP3, R_A, X, t(R_LT), c(l + 1));
			g.mov(R_LT, Y, t(R_B, all(2)));
			g.mov(R_LT, Z, t(R_DIR, all(3)));
			g.two(DP3, R_A, Y, t(R_LT), c(l + 2));
			attenuation(g);
		}
		else if (attnf == 1)
		{
			g.mov(R_LT, X, ONE);
			g.two(DP3, R_LT, Y, t(R_NRM), c(l + 4));
			g.two(MAX, R_LT, Y, t(R_LT), ZERO);
			g.two(DP3, R_A, X, t(R_NRM), t(R_DIR));
			g.two(SGE, R_A, X, t(R_A), ZERO);
			g.two(MUL, R_LT, Y, t(R_LT), t(R_A, all(0)));
			g.two(MUL, R_LT, Z, t(R_LT, all(1)), t(R_LT, all(1)));
			g.two(DP3, R_A, X, t(R_LT), c(l + 1));
			if (diff)
			{
				g.mov(R_RAW, XYZ, c(l + 2));
				normalize(g, R_RAW, R_RAW);
				g.two(DP3, R_A, Y, t(R_LT), t(R_RAW));
			}
			else
				g.two(DP3, R_A, Y, t(R_LT), c(l + 2));
			attenuation(g);
		}
		else
			g.mov(R_ATT, X, ONE);
		if (diff)
		{
			g.two(DP3, R_A, X, t(R_DIR), t(R_NRM));
			if (diff != 1)
				g.two(MAX, R_A, X, t(R_A), ZERO);
			g.two(MUL, R_ATT, X, t(R_ATT), t(R_A));
		}
		g.mad(R_SUM, XYZW, t(R_ATT, all(0)), c(l), t(R_SUM));
	}
	g.two(MAX, R_SUM, XYZW, t(R_SUM), ZERO);
	g.two(MIN, R_SUM, XYZW, t(R_SUM), ONE);
}

void color(Gen &g, const CxGxVsKey *k, u32 ch)
{
	const u32 cc = k->color[ch], ac = k->alpha[ch], to = R_OUT0 + ch;
	const Src vertex = t(R_COL0 + ch), material = c(C_MAT + ch), ambient = c(C_AMB + ch);
	g.mov(R_MAT, XYZ, cc & 1 ? vertex : material);
	g.mov(R_MAT, W, ac & 1 ? vertex : material);
	const bool lit = cc & 2, alpha = ac & 2;
	if (lit || alpha)
	{
		g.mov(R_AMB, XYZ, cc & 0x40 ? vertex : ambient);
		g.mov(R_AMB, W, ac & 0x40 ? vertex : ambient);
	}
	const u32 how = ~0x41u;  /* all but where the colours come from */
	if (lit)
	{
		light(g, cc);
		g.two(MUL, to, alpha && !((cc ^ ac) & how) ? XYZW : XYZ, t(R_SUM), t(R_MAT));
	}
	else
		g.mov(to, XYZ, t(R_MAT));
	if (!alpha)
		g.mov(to, W, t(R_MAT));
	else if (!lit || ((cc ^ ac) & how))
	{
		light(g, ac);
		g.two(MUL, to, W, t(R_SUM), t(R_MAT));
	}
}

void texture(Gen &g, const CxGxVsKey *k, u32 i, const u8 *stored)
{
	const u32 info = k->texInfo[i], type = info >> 4 & 7, row = info >> 7 & 31, to = R_TEX0 + i;
	if (type == 2 || type == 3)
	{
		g.mov(to, XY, t(R_OUT0));
		g.mov(to, Z, ONE);
		return;
	}
	if (type == 1)
	{
		const u32 from = info >> 12 & 7;
		if (from < i)
			g.mov(to, XYZ, t(R_TEX0 + from));
		else
			g.mov(to, XYZ, c(C_OWN, swz(0, 0, 1, 1)));
		return;
	}
	g.mov(R_A, XYZW, c(C_OWN, swz(0, 0, 1, 1)));
	const bool third = info >> 2 & 1;
	const u32 from = row == 0 ? 0 : row == 1 ? 1 : row >= 5 && row <= 12 ? row - 1 : 99;
	if (from != 99 && stored[from] != 0xFF)
		g.mov(R_A, row >= 5 || !third ? XY : XYZ, t(stored[from]));
	if (k->inputs & CX_VS_TEXIDX)
		g.address(X, t(stored[12 + i / 4], all(i & 3)));
	else
		g.address(X, c(C_IDX + (i + 1) / 4, all((i + 1) & 3)));
	g.two(DP4, to, X, t(R_A), rel(0, C_MTX));
	g.two(DP4, to, Y, t(R_A), rel(0, C_MTX + 1));
	if (info >> 1 & 1)
		g.two(DP4, to, Z, t(R_A), rel(0, C_MTX + 2));
	else
		g.mov(to, Z, ONE);
	if (k->dualTex)
	{
		if (k->postNormalize >> i & 1)
			normalize(g, to, to);
		g.mov(R_A, XYZ, t(to));
		g.mov(R_A, W, ONE);
		for (u32 n = 0; n < 3; n++)
			g.two(DP4, to, X >> n, t(R_A), c(C_POST + 3 * i + n));
	}
	if ((info >> 1 & 1) || k->dualTex)
	{
		/* At a third component of 0 the GameCube halves the others and divides by nothing. */
		g.two(SEQ, R_A, X, t(to, all(2)), ZERO);
		g.two(MUL, R_A, Y, t(R_A, all(0)), HALF);
		g.mad(to, XY, t(to), neg(t(R_A, all(1))), t(to));
		g.add(to, Z, t(to), t(R_A, all(0)));
	}
}

}  /* namespace */

u32 vp_attributes(u32 inputs, u8 out[16])
{
	u32 n = 0;
	out[n++] = 0;
	if (inputs & CX_VS_NRM)
		out[n++] = 2;
	if (inputs & CX_VS_COL0)
		out[n++] = 3;
	if (inputs & CX_VS_COL1)
		out[n++] = 4;
	for (u32 i = 0; i < 8; i++)
		if (inputs & CX_VS_TEX0 << i)
			out[n++] = 8 + i;
	if (inputs & CX_VS_TEXIDX)
	{
		out[n++] = 5;
		out[n++] = 6;
	}
	return n;
}

void vp_build(VpProgram *p, const CxGxVsKey *k)
{
	Gen g = { p };
	u8 attribute[16], stored[14];  /* stored: register with the position, normal, colours, 8 coordinates, 2 lists of matrices */
	const u32 n = vp_attributes(k->inputs, attribute);
	memset(p, 0, offsetof(VpProgram, code));
	memset(stored, 0xFF, sizeof stored);
	/* Only what the program goes on to use is worth reading. */
	u32 used = 1 | 2 | 4 | 8;
	for (u32 i = 0; i < k->numTexGen; i++)
		if ((k->texInfo[i] >> 4 & 7) == 0 && (k->texInfo[i] >> 7 & 31) >= 5)
			used |= 1u << ((k->texInfo[i] >> 7 & 31) - 1);
	u32 at = R_IN0;
	for (u32 e = 0; e < n; e++)
	{
		const u32 a = attribute[e], what = a == 0 ? 0 : a < 5 ? a - 1 : a < 8 ? a + 7 : a - 4;
		if (what < 12 && !(used >> what & 1))
			continue;
		const u32 r = a == 0 ? (u32)R_POS : a == 3 ? (u32)R_COL0 : a == 4 ? (u32)R_COL1 : at++;
		stored[what] = r;
		g.add(r, XYZW, in(a), c(C_DEC + 2 * e));
		g.two(MUL, r, XYZW, t(r), c(C_DEC + 2 * e + 1));
	}
	if (!(k->inputs & CX_VS_COL0))
		g.mov(R_COL0, XYZW, ONE);
	if (!(k->inputs & CX_VS_COL1))
		g.mov(R_COL1, XYZW, t(R_COL0));

	/* position and normal as seen from the eye */
	const Src matrix = k->pnIdx ? t(R_POS, all(3)) : c(C_IDX, all(0));
	g.address(X, matrix);
	if (stored[1] != 0xFF)
	{
		g.mov(R_A, X, matrix);
		g.two(MUL, R_A, Y, t(R_A, all(0)), c(C_OWN + 1, all(1)));
		g.one(FLR, R_A, Y, t(R_A));
		g.mad(R_A, X, t(R_A, all(1)), neg(c(C_OWN + 1, all(0))), t(R_A));
		g.address(Y, t(R_A, all(0)));
		for (u32 i = 0; i < 3; i++)
			g.two(DP3, R_NRM, X >> i, t(stored[1]), rel(1, C_NRM + i));
		normalize(g, R_NRM, R_NRM);
	}
	else
		g.mov(R_NRM, XYZ, c(C_OWN, swz(0, 0, 1, 1)));
	g.mov(R_POS, W, ONE);
	for (u32 i = 0; i < 3; i++)
		g.two(DP4, R_EYE, X >> i, t(R_POS), rel(0, C_MTX + i));

	/* projection */
	g.two(MUL, R_CLIP, XY, t(R_EYE), c(C_PROJ, swz(0, 2, 2, 2)));
	g.two(MUL, R_CLIP, Z, t(R_EYE), c(C_PROJ + 1, all(0)));
	g.add(R_CLIP, Z, t(R_CLIP), c(C_PROJ + 1, all(1)));
	if (k->projOrtho)
	{
		g.add(R_CLIP, XY, t(R_CLIP), c(C_PROJ, swz(1, 3, 3, 3)));
		g.mov(R_CLIP, W, ONE);
	}
	else
	{
		g.mad(R_CLIP, XY, t(R_EYE, all(2)), c(C_PROJ, swz(1, 3, 3, 3)), t(R_CLIP));
		g.mov(R_CLIP, W, neg(t(R_EYE, all(2))));
	}
	/* where the viewport puts it; the depth from -w..0 to -w..w */
	g.two(MUL, R_A, XY, t(R_CLIP), c(C_CLIP, swz(0, 2, 2, 2)));
	g.mad(R_A, XY, t(R_CLIP, all(3)), c(C_CLIP, swz(1, 3, 3, 3)), t(R_A));
	g.add(R_A, Z, t(R_CLIP), t(R_CLIP, all(3)));
	g.two(MIN, R_A, Z, t(R_A), t(R_CLIP, all(3)));
	g.mad(R_A, Z, t(R_A), c(C_OWN + 1, all(2)), neg(t(R_CLIP, all(3))));
	g.mov(R_A, W, t(R_CLIP));
	g.out(O_POS, XYZW, t(R_A));

	for (u32 ch = 0; ch < 2; ch++)
	{
		color(g, k, ch);
		g.out(O_COL0 + ch, XYZW, t(R_OUT0 + ch));
		p->outputs |= 5u << ch;
	}
	for (u32 i = 0; i < k->numTexGen; i++)
	{
		texture(g, k, i, stored);
		g.out(O_TEX + i, XYZ, t(R_TEX0 + i));
		p->outputs |= 0x4000u << i;
	}
	p->code[p->count - 1][3] |= 1;
}

u32 vp_projected(const CxGxVsKey *k, const float (*consts)[4])
{
	u32 out = 0;
	for (u32 i = 0; i < k->numTexGen; i++)
	{
		const u32 info = k->texInfo[i], type = info >> 4 & 7, from = info >> 12 & 7;
		bool p = false;
		if (type == 1)
			p = from < i && (out >> from & 1);
		else if (type == 0)
		{
			p = info >> 1 & 1;
			if (k->dualTex)
			{
				const float *m = consts[C_POST + 3 * i + 2];
				if (m[0] || m[1] || (m[2] && (p || (k->postNormalize >> i & 1))) || m[2] + m[3] != 1)
					p = true;
				else if (!m[2])
					p = false;
			}
		}
		if (p)
			out |= 1u << i;
	}
	return out;
}
