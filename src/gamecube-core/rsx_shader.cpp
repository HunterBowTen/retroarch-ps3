/* SPDX-License-Identifier: GPL-2.0-only
 *
 * EXPERIMENT for private use, see libretro.cpp.
 *
 * Writes RSX (NV40) fragment programs for the GameCube's colour stages. What each register means follows
 * HarissaCube's own generator for the Xbox 360, core/gx/cx_gx_shader.cpp. Unlike there, the arithmetic is not
 * rounded to whole steps of 1/255 after each stage; only comparisons are.
 */
#include "rsx_shader.h"

#include <string.h>

enum { MOV = 1, MUL = 2, ADD = 3, MAD = 4, DP3 = 5, MAX = 9, SLT = 0xA, SGE = 0xB, SLE = 0xC, SGT = 0xD, SNE = 0xE, SEQ = 0xF,
       FRC = 0x10, FLR = 0x11, KIL = 0x12, TEX = 0x17, RCP = 0x1A, EX2 = 0x1C, DIV = 0x3A };
enum { XYZW = 0xE4, XXXX = 0, YYYY = 0x55, ZZZZ = 0xAA, WWWW = 0xFF };
enum { M_X = 1, M_Y = 2, M_XY = 3, M_RGB = 7, M_A = 8, M_ALL = 15 };
enum { IN_POS = 0, IN_COL = 1, IN_TEX = 4 };
enum
{
	/* 0-3: the GameCube's registers */
	T_TEX = 4, T_UV, T_A, T_B, T_C,
	T_FIX,             /* and the next one */
	T_W = T_FIX + 2,   /* three */
	T_ALPHA = T_W + 3, T_BUMP, T_PREV_UV,
	T_IND              /* four */
};

struct Src
{
	enum Kind { NONE, TEMP, INPUT, CONST, LIT } kind;
	u32 n, swz;
	int neg;
	float v[4];
};

static Src temp(u32 n, u32 swz = XYZW) { Src s = { Src::TEMP, n, swz, 0, { 0, 0, 0, 0 } }; return s; }
static Src input(u32 n, u32 swz = XYZW) { Src s = { Src::INPUT, n, swz, 0, { 0, 0, 0, 0 } }; return s; }
static Src con(u32 id, u32 swz = XYZW) { Src s = { Src::CONST, id, swz, 0, { 0, 0, 0, 0 } }; return s; }
static Src lit(float x, float y, float z, float w, u32 swz = XYZW) { Src s = { Src::LIT, 0, swz, 0, { x, y, z, w } }; return s; }
static Src lit(float x) { return lit(x, x, x, x, XXXX); }
static Src neg(Src s) { s.neg ^= 1; return s; }
static const Src none = { Src::NONE, 0, XYZW, 0, { 0, 0, 0, 0 } };

/* The swizzle b applied to the result of a. */
static u32 then(u32 a, u32 b)
{
	u32 r = 0;
	for (u32 i = 0; i < 4; i++)
		r |= (a >> (2 * (b >> (2 * i) & 3)) & 3) << (2 * i);
	return r;
}
static Src sw(Src s, u32 b) { s.swz = then(s.swz, b); return s; }
static bool is(const Src &s, float v) { return s.kind == Src::LIT && s.v[0] == v && s.v[1] == v && s.v[2] == v && s.v[3] == v; }

static bool same_const(const Src &a, const Src &b)
{
	return a.kind == b.kind && (a.kind == Src::CONST ? a.n == b.n : !memcmp(a.v, b.v, sizeof a.v));
}

static u32 bits(float v) { u32 u; memcpy(&u, &v, 4); return u; }

struct Emit
{
	FpProgram *f;
	u32 last;
	int sat, scale, cc;  /* for the next instruction only; scale: 0 = 1, 1 = 2, 2 = 4, 3 = 1/2 */

	void op(u32 code, int dst, u32 mask, Src a, Src b = none, Src c = none)
	{
		Src *s[3] = { &a, &b, &c };
		const int doSat = sat, doScale = scale, doCc = cc;
		sat = scale = cc = 0;
		/* One instruction reads at most one input and one constant: move the others to spare registers first. */
		int in = -1, ct = -1;
		u32 spare = T_FIX;
		for (int i = 0; i < 3; i++)
		{
			const bool isIn = s[i]->kind == Src::INPUT, isCt = s[i]->kind == Src::CONST || s[i]->kind == Src::LIT;
			int *seen = isIn ? &in : &ct;
			if (!isIn && !isCt)
				continue;
			if (*seen < 0)
				*seen = i;
			else if (isIn ? s[*seen]->n != s[i]->n : !same_const(*s[*seen], *s[i]))
			{
				Src whole = *s[i];
				whole.swz = XYZW;
				whole.neg = 0;
				op(MOV, spare, M_ALL, whole);
				s[i]->kind = Src::TEMP;
				s[i]->n = spare++;
			}
		}
		if (f->blocks + 2 > FP_MAX_BLOCKS || f->consts >= FP_MAX_CONSTS)
		{
			f->overflow = 1;
			return;
		}
		static const u32 scales[4] = { 0, 1, 2, 5 };
		u32 w[4] = { code << 24 | mask << 9, 7u << 18 | (u32)XYZW << 21, scales[doScale] << 28, 0 };
		if (dst < 0)
			w[0] |= 1u << 30;
		else
		{
			w[0] |= (u32)dst << 1;
			if ((u32)dst + 1 > f->regs)
				f->regs = dst + 1;
		}
		if (doSat)
			w[0] |= 1u << 31;
		if (doCc)
			w[0] |= 1u << 8;
		for (int i = 0; i < 3; i++)
		{
			const Src &x = *s[i];
			u32 r = x.swz << 9 | (u32)x.neg << 17;
			switch (x.kind)
			{
			case Src::NONE: r = (u32)XYZW << 9; break;
			case Src::TEMP: r |= x.n << 2; break;
			case Src::INPUT:
				r |= 1;
				w[0] |= x.n << 13;
				if (x.n >= IN_TEX)
				{
					w[3] |= 0x7FCu << 19;
					f->texcoords |= 1u << (x.n - IN_TEX);
				}
				break;
			default: r |= 2; break;
			}
			w[1 + i] |= r;
		}
		last = f->blocks;
		for (int i = 0; i < 4; i++)
			f->code[f->blocks][i] = fp_word(w[i]);
		f->blocks++;
		if (ct >= 0)
		{
			const Src &x = *s[ct];
			for (int i = 0; i < 4; i++)
				f->code[f->blocks][i] = x.kind == Src::LIT ? fp_word(bits(x.v[i])) : 0;
			if (x.kind == Src::CONST)
			{
				f->at[f->consts].block = (u16)f->blocks;
				f->at[f->consts++].id = (u16)x.n;
			}
			f->blocks++;
		}
	}
	void tex(u32 map, int dst, Src at)
	{
		op(TEX, dst, M_ALL, at);
		if (!f->overflow)
			f->code[last][0] |= fp_word(map << 17);
	}
	/* Ends the pixel if the register's x is 0. */
	void kill_if_zero(int t)
	{
		cc = 1;
		op(MOV, t, M_X, temp(t, XXXX));
		op(KIL, -1, 0, none);
		if (!f->overflow)
			f->code[last][1] = fp_word(2u << 18 | (u32)XYZW << 9);  /* "equal to 0", x for all four */
		f->kill = 1;
	}
	void end()
	{
		if (f->kill)
			op(MOV, 0, M_ALL, temp(0));  /* not on the instruction that ends a pixel */
		if (f->blocks)
			f->code[last][0] |= fp_word(1);
	}
};

static void start(FpProgram *f, Emit *e)
{
	f->blocks = f->consts = f->texcoords = 0;
	f->regs = 2;
	f->kill = f->overflow = f->depth = 0;
	f->alphaFunc = 7;
	f->alphaWhich = 0;
	memset(e, 0, sizeof *e);
	e->f = f;
}

/* ---- colour stages ---- */

struct Tev
{
	Emit e;
	const CxGxPipe *p;
	u32 written;      /* two bits a register: colour, alpha */
	u32 wide;         /* the same, for values that may be outside 0..1 */
	u32 texSwap, rasSwap;
	u32 proj, nInd, nCoord;
	Src ras, konst, konstA;
	bool texOn;

	Src reg(u32 r, bool alpha)
	{
		return written >> (2 * r + alpha) & 1 ? temp(r) : con(FC_REG + r);
	}
	Src color_in(u32 i)
	{
		if (i < 8)
			return sw(reg(i / 2, i & 1), i & 1 ? WWWW : XYZW);
		switch (i)
		{
		case 8: return texOn ? temp(T_TEX, texSwap) : lit(0);
		case 9: return texOn ? temp(T_TEX, then(texSwap, WWWW)) : lit(0);
		case 10: return ras;
		case 11: return sw(ras, WWWW);
		case 12: return lit(1);
		case 13: return lit(128.0f / 255.0f);
		case 14: return konst;
		default: return lit(0);
		}
	}
	Src alpha_in(u32 i)
	{
		if (i < 4)
			return sw(reg(i, true), WWWW);
		switch (i)
		{
		case 4: return texOn ? temp(T_TEX, then(texSwap, WWWW)) : lit(0);
		case 5: return sw(ras, WWWW);
		case 6: return konstA;
		default: return lit(0);
		}
	}
	/* The first three inputs of a stage are 8 bits: a larger register value wraps round. */
	Src in8(Src s, bool isReg, u32 bit, u32 mask, int t)
	{
		if (!isReg || !(wide >> bit & 1))
			return s;
		const Src k = lit(255.0f / 256, 0.5f / 256, 0, 0), back = lit(256.0f / 255, -0.5f / 255, 0, 0);
		e.op(MAD, t, mask, s, sw(k, XXXX), sw(k, YYYY));
		e.op(FRC, t, mask, temp(t));
		e.op(MAD, t, mask, temp(t), sw(back, XXXX), sw(back, YYYY));
		return temp(t);
	}
	Src color8(u32 i, int t) { return in8(color_in(i), i < 8, i, M_RGB, t); }
	Src alpha8(u32 i, int t) { return in8(alpha_in(i), i < 4, 2 * i + 1, M_ALL, t); }

	/* dst = (d +- (a * (1 - c) + b * c) + bias) * scale */
	void blend(int dst, u32 mask, Src a, Src b, Src c, Src d, u32 bias, bool sub, int scale, bool clamp)
	{
		const float add = bias == 1 ? 128.0f / 255 : bias == 2 ? -128.0f / 255 : 0;
		const bool noD = is(d, 0) && add == 0;
		Src x, y = none;      /* the product, or x alone */
		bool product = false;
		if (is(c, 0)) x = a;
		else if (is(c, 1)) x = b;
		else if (is(a, 0) && is(b, 0)) x = lit(0);
		else if (is(a, 0) && is(b, 1)) x = c;
		else if (is(a, 0)) x = b, y = c, product = true;
		else
		{
			const bool done = noD && !sub;
			if (is(b, 0) && done)
			{
				e.sat = clamp, e.scale = scale;
				e.op(MAD, dst, mask, neg(a), c, a);
				return;
			}
			e.op(MAD, T_A, mask, neg(a), c, a);
			if (!is(b, 0))
			{
				if (done)
				{
					e.sat = clamp, e.scale = scale;
					e.op(MAD, dst, mask, b, c, temp(T_A));
					return;
				}
				e.op(MAD, T_A, mask, b, c, temp(T_A));
			}
			x = temp(T_A);
		}
		if (add != 0)
		{
			if (is(d, 0))
				d = lit(add);
			else
			{
				e.op(ADD, T_B, mask, d, lit(add));
				d = temp(T_B);
			}
		}
		if (sub)
			x = neg(x);
		e.sat = clamp, e.scale = scale;
		if (product && noD) e.op(MUL, dst, mask, x, y);
		else if (product) e.op(MAD, dst, mask, x, y, d);
		else if (noD) e.op(MOV, dst, mask, x);
		else if (is(x, 0)) e.op(MOV, dst, mask, d);
		else e.op(ADD, dst, mask, d, x);
	}

	/* A colour's red, green and blue as one whole number in x; parts: how many count. */
	void number(int t, Src s, int parts)
	{
		const Src k = lit(255, 0.5f, 0, 0);
		e.op(MAD, t, M_RGB, s, sw(k, XXXX), sw(k, YYYY));
		e.op(FLR, t, M_RGB, temp(t));
		if (parts > 1)
			e.op(DP3, t, M_X, temp(t), lit(1, 256, parts > 2 ? 65536 : 0, 0));
	}
	/* dst = d + (a > b or a == b ? c : 0) */
	void compare(int dst, u32 mask, u32 mode, Src a, Src b, Src c, Src d, bool clamp)
	{
		const u32 test = mode & 1 ? SEQ : SGT;
		Src pass = temp(T_A);
		if (mode < 6)
		{
			number(T_A, a, mode / 2 + 1);
			number(T_B, b, mode / 2 + 1);
			e.op(test, T_A, M_X, temp(T_A, XXXX), temp(T_B, XXXX));
			pass = temp(T_A, XXXX);
		}
		else
		{
			const Src k = lit(255, 0.5f, 0, 0);
			e.op(MAD, T_A, mask, a, sw(k, XXXX), sw(k, YYYY));
			e.op(FLR, T_A, mask, temp(T_A));
			e.op(MAD, T_B, mask, b, sw(k, XXXX), sw(k, YYYY));
			e.op(FLR, T_B, mask, temp(T_B));
			e.op(test, T_A, mask, temp(T_A), temp(T_B));
		}
		e.sat = clamp;
		e.op(MAD, dst, mask, pass, c, d);
	}

	/* x and y of a coordinate, with the third component divided out. */
	Src flat(u32 coord)
	{
		if (!(proj >> coord & 1))
			return input(IN_TEX + coord);
		e.op(DIV, T_UV, M_XY, input(IN_TEX + coord), input(IN_TEX + coord, ZZZZ));
		return temp(T_UV);
	}
	void coordinate(u32 i, u32 coord, u32 map, bool on);
	void stage(u32 i);
};

static const float konst_step[8] = { 1, 223 / 255.0f, 191 / 255.0f, 159 / 255.0f, 128 / 255.0f, 96 / 255.0f, 64 / 255.0f, 32 / 255.0f };

static Src konst_part(u32 sel) { return con(FC_KONST + (sel & 3), ((sel - 16) >> 2) * 0x55); }
static Src konst_color(u32 sel)
{
	return sel < 8 ? lit(konst_step[sel]) : sel < 12 ? lit(0) : sel < 16 ? con(FC_KONST + sel - 12) : konst_part(sel);
}
static Src konst_alpha(u32 sel) { return sel < 8 ? lit(konst_step[sel]) : sel < 16 ? lit(0) : konst_part(sel); }

/* Reads the stage's texture. Without an indirect look-up its place is a scale; with one, texels are counted. */
void Tev::coordinate(u32 i, u32 coord, u32 map, bool on)
{
	const u32 ind = p->tevInd[i], next = i < (p->genMode >> 10 & 15) ? p->tevInd[i + 1] : 0;
	const bool have = coord < nCoord, keep = next >> 20 & 1;
	if (!ind && !keep)
	{
		if (!on)
			return;
		if (have)
			e.op(MUL, T_UV, M_XY, flat(coord), con(FC_UV + 8 * coord + map));
		else
			e.op(MOV, T_UV, M_XY, lit(0));
		e.tex(map, T_TEX, temp(T_UV));
		return;
	}
	if (have)
		e.op(MUL, T_UV, M_XY, flat(coord), con(FC_SIZE + coord));
	else
		e.op(MOV, T_UV, M_XY, lit(0));
	if (ind)
	{
		static const float div[4] = { 1, 8, 16, 32 }, low[4] = { 8, 8, 16, 32 }, up[4] = { 1, 32, 16, 8 };
		static const int wrap[8] = { 0, 256, 128, 64, 32, 16, -1, -1 };
		const u32 st = ind & 3, fmt = ind >> 2 & 3, bias = ind >> 4 & 7, bs = ind >> 7 & 3, mtx = ind >> 9 & 15;
		const Src look = temp(T_IND + st);
		const bool there = st < nInd;
		if (there)
		{
			if (fmt)
			{
				e.op(MUL, T_C, M_RGB, look, lit(1 / div[fmt]));
				e.op(FLR, T_C, M_RGB, temp(T_C));
			}
			else
				e.op(MOV, T_C, M_RGB, look);
			if (bs)
			{
				/* The low bits of the look-up, moved up; or, in the 8-bit format, its high five. */
				e.op(MUL, T_BUMP, M_X, sw(look, (bs - 1) * 0x55), lit(1 / low[fmt]));
				e.op(fmt ? FRC : FLR, T_BUMP, M_X, temp(T_BUMP, XXXX));
				e.op(MUL, T_BUMP, M_X, temp(T_BUMP, XXXX), lit(low[fmt] * up[fmt] / 255));
			}
			if (bias)
			{
				const float b = fmt ? 1 : -128;
				e.op(ADD, T_C, M_RGB, temp(T_C), lit(bias & 1 ? b : 0, bias & 2 ? b : 0, bias & 4 ? b : 0, 0));
			}
		}
		const bool move = (mtx & 3) && there;
		const u32 m = move ? (mtx & 3) - 1 : 0;
		if (move && mtx < 4)
		{
			e.op(DP3, T_A, M_X, con(FC_IND_MTX + 2 * m), temp(T_C));
			e.op(DP3, T_A, M_Y, con(FC_IND_MTX + 2 * m + 1), temp(T_C));
		}
		else if (move)
		{
			e.op(MUL, T_A, M_XY, temp(T_UV), temp(T_C, mtx < 8 ? XXXX : YYYY));
			e.op(MUL, T_A, M_XY, temp(T_A), con(FC_IND_MTX + 2 * m, WWWW));  /* w: its scale / 256 */
		}
		for (int k = 0; k < 2; k++)
		{
			const int w = wrap[ind >> (k ? 16 : 13) & 7];
			if (w < 0)
				e.op(MOV, T_UV, M_X << k, lit(0));
			else if (w > 0)
			{
				e.op(MUL, T_UV, M_X << k, temp(T_UV), lit(1.0f / w));
				e.op(FRC, T_UV, M_X << k, temp(T_UV));
				e.op(MUL, T_UV, M_X << k, temp(T_UV), lit((float)w));
			}
		}
		if (move)
			e.op(ADD, T_UV, M_XY, temp(T_UV), temp(T_A));
		if ((ind >> 20 & 1) && i)
			e.op(ADD, T_UV, M_XY, temp(T_UV), temp(T_PREV_UV));
	}
	if (keep)
		e.op(MOV, T_PREV_UV, M_XY, temp(T_UV));
	if (!on)
		return;
	e.op(MUL, T_UV, M_XY, temp(T_UV), con(FC_MAP + map));
	e.tex(map, T_TEX, temp(T_UV));
}

static u32 swap_table(const CxGxPipe *p, u32 n) { return (p->ksel[2 * n] & 15) | (p->ksel[2 * n + 1] & 15) << 4; }

void Tev::stage(u32 i)
{
	const u32 c = p->tevColor[i], a = p->tevAlpha[i], order = p->tref[i / 2] >> (12 * (i & 1));
	const u32 ksel = p->ksel[i / 2], chan = order >> 7 & 7;
	const u32 cDest = c >> 22 & 3, aDest = a >> 22 & 3;
	const bool cClamp = c >> 19 & 1, aClamp = a >> 19 & 1;
	texOn = order >> 6 & 1;
	coordinate(i, order >> 3 & 7, order & 7, texOn);
	texSwap = swap_table(p, a >> 2 & 3);
	rasSwap = swap_table(p, a & 3);
	konst = konst_color(ksel >> (i & 1 ? 14 : 4) & 31);
	konstA = konst_alpha(ksel >> (i & 1 ? 19 : 9) & 31);
	ras = lit(0);
	if (chan < 2)
		ras = input(IN_COL + chan, rasSwap);
	else if ((chan == 5 || chan == 6) && p->tevInd[i] && (p->tevInd[i] & 3) < nInd && (p->tevInd[i] >> 7 & 3))
		ras = temp(T_BUMP, XXXX);

	/* The alpha part may still read the colours from before this stage: such a comparison goes first. */
	const u32 aMode = (a >> 20 & 3) << 1 | (a >> 18 & 1);
	const bool aCompare = (a >> 16 & 3) == 3, first = aCompare && aMode < 6;
	if (first)
	{
		const Src x = color8(c >> 12 & 15, T_W), y = color8(c >> 8 & 15, T_W + 1), z = alpha8(a >> 7 & 7, T_W + 2);
		compare(T_ALPHA, M_A, aMode, x, y, z, alpha_in(a >> 4 & 7), aClamp);
	}
	{
		const Src x = color8(c >> 12 & 15, T_W), y = color8(c >> 8 & 15, T_W + 1), z = color8(c >> 4 & 15, T_W + 2);
		const Src d = color_in(c & 15);
		if ((c >> 16 & 3) != 3)
			blend(cDest, M_RGB, x, y, z, d, c >> 16 & 3, c >> 18 & 1, c >> 20 & 3, cClamp);
		else
			compare(cDest, M_RGB, (c >> 20 & 3) << 1 | (c >> 18 & 1), x, y, z, d, cClamp);
	}
	if (first)
		e.op(MOV, aDest, M_A, temp(T_ALPHA));
	else
	{
		const Src x = alpha8(a >> 13 & 7, T_W), y = alpha8(a >> 10 & 7, T_W + 1), z = alpha8(a >> 7 & 7, T_W + 2);
		const Src d = alpha_in(a >> 4 & 7);
		if (!aCompare)
			blend(aDest, M_A, x, y, z, d, a >> 16 & 3, a >> 18 & 1, a >> 20 & 3, aClamp);
		else
			compare(aDest, M_A, aMode, x, y, z, d, aClamp);
	}
	written |= 1u << (2 * cDest) | 2u << (2 * aDest);
	wide = cClamp ? wide & ~(1u << (2 * cDest)) : wide | 1u << (2 * cDest);
	wide = aClamp ? wide & ~(2u << (2 * aDest)) : wide | 2u << (2 * aDest);
}

/* ---- after the stages ---- */

static Src alpha_side(Emit *e, u32 func, u32 which)
{
	static const u32 set[8] = { 0, SLT, SEQ, SLE, SGT, SNE, SGE, 0 };
	if (func == 0 || func == 7)
		return lit(func ? 1 : 0);
	e->op(set[func], T_B, M_X << which, temp(T_A, XXXX), con(FC_ALPHA, which * 0x55));
	return temp(T_B, which * 0x55);
}

static void alpha_test(FpProgram *f, Emit *e, const CxGxPipe *p)
{
	const int f0 = p->alphaFunc & 7, f1 = p->alphaFunc >> 3 & 7, logic = p->alphaFunc >> 6 & 3;
	int one = -1, which = 0;
	if (logic == 0)
		one = !f0 || !f1 ? 0 : f0 == 7 ? (which = 1, f1) : f1 == 7 ? f0 : -1;
	else if (logic == 1)
		one = f0 == 7 || f1 == 7 ? 7 : !f0 ? (which = 1, f1) : !f1 ? f0 : -1;
	/* The RSX can do one comparison itself, but only with the alpha that is written. */
	if (one == 7 || (one >= 0 && p->dstAlphaOn != 1))
	{
		f->alphaFunc = one;
		f->alphaWhich = which;
		return;
	}
	const Src k = lit(255, 0.5f, 0, 0);
	e->op(MAD, T_A, M_X, temp(0, WWWW), sw(k, XXXX), sw(k, YYYY));
	e->op(FLR, T_A, M_X, temp(T_A, XXXX));
	const Src x = alpha_side(e, f0, 0), y = alpha_side(e, f1, 1);
	e->op(logic == 0 ? MUL : logic == 1 ? MAX : logic == 2 ? SNE : SEQ, T_B, M_X, x, y);
	e->kill_if_zero(T_B);
}

static void fog(Emit *e, const CxGxPipe *p)
{
	const u32 type = p->fogMode >> 1 & 7;
	const Src c = con(FC_FOG), z = input(IN_POS, ZZZZ), t = temp(T_A, XXXX);
	if (!type)
		return;
	if (p->fogMode & 1)
	{
		e->sat = 1;
		e->op(MAD, T_A, M_X, z, sw(c, XXXX), sw(c, WWWW));
	}
	else
	{
		e->op(MAD, T_A, M_X, z, sw(c, ZZZZ), sw(c, YYYY));
		e->op(RCP, T_A, M_X, t);
		e->sat = 1;
		e->op(MAD, T_A, M_X, t, sw(c, XXXX), sw(c, WWWW));
	}
	if (type >= 4)
	{
		if (type >= 6)
			e->op(ADD, T_A, M_X, lit(1), neg(t));
		if (type & 1)
			e->op(MUL, T_A, M_X, t, t);
		e->op(MUL, T_A, M_X, t, lit(-8));
		e->op(EX2, T_A, M_X, t);
		if (type < 6)
			e->op(ADD, T_A, M_X, lit(1), neg(t));
	}
	e->op(MAD, T_B, M_RGB, neg(t), temp(0), temp(0));
	e->op(MAD, 0, M_RGB, t, con(FC_FOG_COLOR), temp(T_B));
}

/* The depth from the last texture read, in place of the triangle's own or added to it. The RSX takes it from R1.z. */
static void depth(FpProgram *f, Emit *e, const CxGxPipe *p)
{
	static const float u = 255 / 16777216.0f;
	const u32 type = p->zTex & 3, op = p->zTex >> 2 & 3;
	const Src texel = temp(T_TEX), bias = con(FC_ALPHA, WWWW);
	if (!op)
		return;
	if (type == 0)
		e->op(MUL, T_A, M_X, sw(texel, WWWW), lit(u));
	else if (type == 1)
		e->op(DP3, T_A, M_X, temp(T_TEX, 3), lit(u * 256, u, 0, 0));  /* alpha, red */
	else
		e->op(DP3, T_A, M_X, texel, lit(u * 65536, u * 256, u, 0));
	e->op(ADD, T_A, M_X, temp(T_A, XXXX), bias);
	if (op == 1)
	{
		e->op(MAD, T_A, M_X, input(IN_POS, ZZZZ), lit(16777215 / 16777216.0f), temp(T_A, XXXX));
		e->op(FRC, T_A, M_X, temp(T_A, XXXX));
	}
	e->op(MUL, 1, 4, temp(T_A, XXXX), lit(16777216 / 16777215.0f));
	f->depth = 1;
	if (f->regs < 2)
		f->regs = 2;
}

void fp_tev(FpProgram *f, const CxGxPipe *p, u32 projected)
{
	static Tev t;
	const u32 stages = (p->genMode >> 10 & 15) + 1;
	start(f, &t.e);
	t.p = p;
	t.written = 0;
	t.wide = p->genMode >> 24;
	t.proj = projected;
	t.nCoord = p->genMode & 15;
	t.nInd = p->genMode >> 16 & 7;
	if (t.nInd > 4)
		t.nInd = 4;
	for (u32 i = 0; i < t.nInd; i++)
	{
		const u32 map = p->indRef >> (6 * i) & 7, coord = p->indRef >> (6 * i + 3) & 7;
		const Src k = lit(255, 0.5f, 0, 0);
		if (coord < t.nCoord)
			t.e.op(MUL, T_UV, M_XY, t.flat(coord), con(FC_IND_UV + i));
		else
			t.e.op(MOV, T_UV, M_XY, lit(0));
		t.e.tex(map, T_A, temp(T_UV));
		/* alpha, blue, green as x, y, z */
		t.e.op(MAD, T_IND + i, M_RGB, temp(T_A, 3 | 2 << 2 | 1 << 4), sw(k, XXXX), sw(k, YYYY));
		t.e.op(FLR, T_IND + i, M_RGB, temp(T_IND + i));
	}
	for (u32 i = 0; i < stages; i++)
		t.stage(i);

	const u32 cLast = p->tevColor[stages - 1] >> 22 & 3, aLast = p->tevAlpha[stages - 1] >> 22 & 3;
	const Src color = t.in8(temp(cLast), true, 2 * cLast, M_RGB, T_W), alpha = t.in8(temp(aLast), true, 2 * aLast + 1, M_A, T_W + 1);
	if (color.n)
		t.e.op(MOV, 0, M_RGB, color);
	if (alpha.n)
		t.e.op(MOV, 0, M_A, alpha);
	alpha_test(f, &t.e, p);
	fog(&t.e, p);
	if (p->dstAlphaOn == 1)
		t.e.op(MOV, 0, M_A, con(FC_ALPHA, ZZZZ));
	depth(f, &t.e, p);
	t.e.end();
}

void fp_copy(FpProgram *f, u32 format, int intensity, int depth)
{
	Emit e;
	u32 swz = XYZW;
	start(f, &e);
	e.tex(0, 1, input(IN_TEX));
	if (intensity && format <= 3 && !depth)
	{
		e.op(DP3, 1, M_RGB, temp(1), lit(66 / 256.0f, 129 / 256.0f, 25 / 256.0f, 0));
		e.op(ADD, 1, M_RGB, temp(1), lit(16.0f / 255));
	}
	switch (format)
	{
	case 0: case 1: case 8: swz = XXXX; break;
	case 2: case 3: swz = 3 << 6; break;
	case 7: swz = WWWW; break;
	case 9: swz = YYYY; break;
	case 10: swz = ZZZZ; break;
	case 11: swz = 1 << 6; break;
	case 12: swz = 1 | 1 << 2 | 1 << 4 | 2 << 6; break;
	}
	/* Depth and stencil as a colour: the depth's bytes stand in alpha, red and green. */
	e.op(MOV, 0, M_ALL, temp(1, then(depth ? 3 | 0 << 2 | 1 << 4 | 2 << 6 : (int)XYZW, swz)));
	if (format == 4 || (depth && format == 6))
		e.op(MOV, 0, M_A, lit(1));
	e.end();
}

void fp_constant(const CxGxPipe *p, const float size[8][2], u32 id, float o[4])
{
	o[0] = o[1] = o[2] = o[3] = 0;
	if (id < FC_KONST) memcpy(o, p->tevReg[id], 16);
	else if (id < FC_ALPHA) memcpy(o, p->konst[id - FC_KONST], 16);
	else if (id == FC_ALPHA) o[0] = p->alphaRef[0], o[1] = p->alphaRef[1], o[2] = p->dstAlpha, o[3] = p->zTexBias / 16777216;
	else if (id == FC_FOG)
	{
		o[0] = p->fogMode & 1 ? p->fog[0] : p->fog[0] * 16777215.0f;
		o[1] = p->fog[1];
		o[2] = -16777215.0f * p->fog[2];
		o[3] = -p->fog[3];
	}
	else if (id == FC_FOG_COLOR) memcpy(o, p->fogColor, 16);
	else if (id < FC_MAP) o[0] = p->su[id - FC_SIZE][0], o[1] = p->su[id - FC_SIZE][1];
	else if (id < FC_IND_MTX) o[0] = 1 / size[id - FC_MAP][0], o[1] = 1 / size[id - FC_MAP][1];
	else if (id < FC_IND_UV)
	{
		const u32 m = (id - FC_IND_MTX) / 2;
		memcpy(o, p->indMtx[m][(id - FC_IND_MTX) & 1], 12);
		o[3] = p->indMtx[m][0][3] / 256;
	}
	else if (id < FC_UV)
	{
		const u32 i = id - FC_IND_UV, map = p->indRef >> (6 * i) & 7, coord = p->indRef >> (6 * i + 3) & 7, s = p->indShift >> (8 * i);
		o[0] = p->su[coord][0] / (float)(1u << (s & 15)) / size[map][0];
		o[1] = p->su[coord][1] / (float)(1u << (s >> 4 & 15)) / size[map][1];
	}
	else
	{
		const u32 coord = (id - FC_UV) >> 3, map = (id - FC_UV) & 7;
		o[0] = p->su[coord][0] / size[map][0];
		o[1] = p->su[coord][1] / size[map][1];
	}
}
