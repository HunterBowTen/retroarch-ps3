/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Runs the fragment programs of src/gamecube-core/rsx_shader.cpp for random colour stages in a small interpreter of the
 * RSX's instructions, and compares colour, fog and depth with whole-number arithmetic as in the GameCube. Run by scripts/gamecube-core-test.sh. */
#include "rsx_shader.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static u32 word(u32 v) { return fp_word(v); }
static float number(u32 v) { v = word(v); float f; memcpy(&f, &v, 4); return f; }

struct In { float pos[4], col[2][4], tex[8][4]; float texel[8][4]; };

static float out_depth;

static bool run(const FpProgram *f, const In *in, float out[4])
{
	float r[64][4], cc[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < 64; i++)
		for (int k = 0; k < 4; k++)
			r[i][k] = NAN;  /* a register read before it is written spoils the result */
	for (u32 b = 0; b < f->blocks;)
	{
		u32 w[4];
		for (int i = 0; i < 4; i++)
			w[i] = word(f->code[b][i]);
		b++;
		const u32 op = w[0] >> 24 & 63, dst = w[0] >> 1 & 63, mask = w[0] >> 9 & 15, input = w[0] >> 13 & 15;
		float s[3][4], v[4] = { 0, 0, 0, 0 }, c[4] = { 0, 0, 0, 0 };
		bool constant = false;
		for (int i = 0; i < 3; i++)
			constant |= (w[1 + i] & 3) == 2;
		if (constant)
		{
			for (int k = 0; k < 4; k++)
				c[k] = number(f->code[b][k]);
			b++;
		}
		for (int i = 0; i < 3; i++)
		{
			const u32 x = w[1 + i];
			const float *from = (x & 3) == 0 ? r[x >> 2 & 63] : (x & 3) == 2 ? c : input == 0 ? in->pos : input < 3 ? in->col[input - 1] : in->tex[input - 4];
			for (int k = 0; k < 4; k++)
				s[i][k] = from[x >> (9 + 2 * k) & 3] * (x >> 17 & 1 ? -1 : 1);
		}
		if (op == 0x12)
		{
			if (cc[w[1] >> 21 & 3] == 0)
				return false;
			continue;
		}
		for (int k = 0; k < 4; k++)
		{
			const float x = s[0][k], y = s[1][k], z = s[2][k];
			switch (op)
			{
			case 1: v[k] = x; break;
			case 2: v[k] = x * y; break;
			case 3: v[k] = x + y; break;
			case 4: v[k] = x * y + z; break;
			case 5: v[k] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2]; break;
			case 9: v[k] = fmaxf(x, y); break;
			case 0xA: v[k] = x < y; break;
			case 0xB: v[k] = x >= y; break;
			case 0xC: v[k] = x <= y; break;
			case 0xD: v[k] = x > y; break;
			case 0xE: v[k] = x != y; break;
			case 0xF: v[k] = x == y; break;
			case 0x10: v[k] = x - floorf(x); break;
			case 0x11: v[k] = floorf(x); break;
			case 0x17: v[k] = in->texel[w[0] >> 17 & 15][k]; break;
			case 0x1A: v[k] = 1 / s[0][0]; break;
			case 0x1C: v[k] = exp2f(s[0][0]); break;
			case 0x3A: v[k] = x / s[1][0]; break;
			default: printf("unknown instruction %02x\n", op); exit(1);
			}
			static const float scale[8] = { 1, 2, 4, 8, 1, .5f, .25f, .125f };
			v[k] *= scale[w[2] >> 28 & 7];
			if (w[0] >> 31)
				v[k] = fminf(fmaxf(v[k], 0), 1);
		}
		for (int k = 0; k < 4; k++)
			if (mask >> k & 1)
			{
				if (!(w[0] >> 30 & 1)) r[dst][k] = v[k];
				if (w[0] >> 8 & 1) cc[k] = v[k];
			}
		if (w[0] & 1)
		{
			if (b != f->blocks) { printf("ends too early\n"); exit(1); }
			memcpy(out, r[0], 16);
			out_depth = r[1][2];
			return true;
		}
	}
	printf("no end\n");
	exit(1);
}

/* ---- the same in whole numbers ---- */

static int clampv(int v, bool on) { return on ? (v < 0 ? 0 : v > 255 ? 255 : v) : v < -1024 ? -1024 : v > 1023 ? 1023 : v; }

static int blend(int a, int b, int c, int d, u32 bias, u32 sub, u32 scale)
{
	static const int adds[3] = { 0, 128, -128 };
	a &= 255, b &= 255, c &= 255;
	c += c >> 7;
	int l = a * (256 - c) + b * c;
	if (scale < 3) l *= 1 << scale;
	l = (l + (scale == 3 ? 0 : sub ? 127 : 128)) >> 8;
	int r = d + adds[bias];
	if (scale < 3) r *= 1 << scale;
	r += sub ? -l : l;
	return scale == 3 ? r >> 1 : r;
}

static bool tev(const CxGxPipe *p, const int regs[4][4], const int konst[4][4], const int ras[2][4], const int texel[8][4], int out[4])
{
	static const int step[8] = { 255, 223, 191, 159, 128, 96, 64, 32 };
	int r[4][4];
	memcpy(r, regs, sizeof r);
	const u32 stages = (p->genMode >> 10 & 15) + 1;
	u32 cd = 0, ad = 0;
	for (u32 i = 0; i < stages; i++)
	{
		const u32 c = p->tevColor[i], a = p->tevAlpha[i], order = p->tref[i / 2] >> (12 * (i & 1)), ks = p->ksel[i / 2];
		const u32 kc = ks >> (i & 1 ? 14 : 4) & 31, ka = ks >> (i & 1 ? 19 : 9) & 31, chan = order >> 7 & 7;
		int t[4], s[4], k[4], in[16][3], ain[8];
		for (int n = 0; n < 4; n++)
		{
			const u32 ts = a >> 2 & 3, rs = a & 3;
			t[n] = order >> 6 & 1 ? texel[order & 7][p->ksel[2 * ts + n / 2] >> (2 * (n & 1)) & 3] : 0;
			s[n] = chan < 2 ? ras[chan][p->ksel[2 * rs + n / 2] >> (2 * (n & 1)) & 3] : 0;
			const u32 sel = n < 3 ? kc : ka;
			k[n] = sel < 8 ? step[sel] : sel < 12 ? 0 : sel < 16 ? (n < 3 ? konst[sel - 12][n] : 0) : konst[sel & 3][(sel - 16) >> 2];
		}
		for (int n = 0; n < 3; n++)
		{
			for (int g = 0; g < 4; g++)
				in[2 * g][n] = r[g][n], in[2 * g + 1][n] = r[g][3];
			in[8][n] = t[n], in[9][n] = t[3], in[10][n] = s[n], in[11][n] = s[3], in[12][n] = 255, in[13][n] = 128, in[14][n] = k[n], in[15][n] = 0;
		}
		for (int g = 0; g < 4; g++)
			ain[g] = r[g][3];
		ain[4] = t[3], ain[5] = s[3], ain[6] = k[3], ain[7] = 0;
		const int *A = in[c >> 12 & 15], *B = in[c >> 8 & 15], *C = in[c >> 4 & 15], *D = in[c & 15];
		int res[4];
		for (int n = 0; n < 4; n++)
		{
			const u32 w = n < 3 ? c : a, bias = w >> 16 & 3, sub = w >> 18 & 1, scale = w >> 20 & 3, mode = scale << 1 | sub;
			const int x = n < 3 ? A[n] : ain[a >> 13 & 7], y = n < 3 ? B[n] : ain[a >> 10 & 7], z = n < 3 ? C[n] : ain[a >> 7 & 7];
			const int d = n < 3 ? D[n] : ain[a >> 4 & 7];
			int v;
			if (bias != 3)
				v = blend(x, y, z, d, bias, sub, scale);
			else
			{
				int p1 = x & 255, p2 = y & 255;
				if (mode < 6)
				{
					p1 = p2 = 0;
					for (u32 g = 0; g <= mode / 2; g++)
						p1 |= (A[g] & 255) << (8 * g), p2 |= (B[g] & 255) << (8 * g);
				}
				v = d + ((sub ? p1 == p2 : p1 > p2) ? z & 255 : 0);
			}
			res[n] = clampv(v, w >> 19 & 1);
		}
		cd = c >> 22 & 3, ad = a >> 22 & 3;
		memcpy(r[cd], res, 12);
		r[ad][3] = res[3];
	}
	for (int n = 0; n < 3; n++)
		out[n] = r[cd][n] & 255;
	out[3] = r[ad][3] & 255;
	const u32 f0 = p->alphaFunc & 7, f1 = p->alphaFunc >> 3 & 7;
	const int q = out[3], r0 = (int)p->alphaRef[0], r1 = (int)p->alphaRef[1];
	const auto test = [q](u32 f, int ref) { return ((f & 1) && q < ref) || ((f & 2) && q == ref) || ((f & 4) && q > ref); };
	const bool x = test(f0, r0), y = test(f1, r1);
	const u32 logic = p->alphaFunc >> 6 & 3;
	return logic == 0 ? x && y : logic == 1 ? x || y : logic == 2 ? x != y : x == y;
}

/* Fog over the finished colour, as in cx_gx_draw.cpp. False: too steep there to compare. */
static bool fog(const CxGxPipe *p, u32 z, int out[4])
{
	const u32 type = p->fogMode >> 1 & 7, shift = (u32)lroundf(log2f(1 / p->fog[2]));
	if (!type)
		return true;
	float ze;
	if (p->fogMode & 1)
		ze = p->fog[0] * (z / 16777215.0f);
	else
	{
		const int den = (int)p->fog[1] - (int)(z >> shift);
		if (abs(den) < 20000)
			return false;
		ze = p->fog[0] * 16777215.0f / den;
	}
	ze = fminf(fmaxf(ze - p->fog[3], 0), 1);
	const float f = type == 4 ? 1 - powf(2, -8 * ze) : type == 5 ? 1 - powf(2, -8 * ze * ze) : type == 6 ? powf(2, -8 * (1 - ze)) : type == 7 ? powf(2, -8 * (1 - ze) * (1 - ze)) : ze;
	const int n = (int)fminf(f * 256, 256);
	for (int k = 0; k < 3; k++)
		out[k] = (out[k] * (256 - n) + (int)lroundf(p->fogColor[k] * 255) * n) >> 8;
	return true;
}

static u32 rnd(void) { return (u32)random() ^ (u32)random() << 16; }

int main(int argc, char **argv)
{
	const int rounds = argc > 1 ? atoi(argv[1]) : 200000;
	/* [0]: no comparisons between stages' results and no unclamped values: rounding is the only difference. */
	int depths = 0, bad[2] = { 0, 0 }, count[2] = { 0, 0 }, killed = 0, most = 0;
	u32 longest = 0;
	static FpProgram f;
	for (int n = 0; n < rounds; n++)
	{
		static CxGxPipe p;
		const int hard = n & 1;
		int regs[4][4], konst[4][4], ras[2][4], texel[8][4], want[4];
		In in;
		memset(&p, 0, sizeof p);
		memset(&in, 0, sizeof in);
		const u32 stages = 1 + rnd() % (hard ? 4 : 2);
		p.genMode = 2 | (stages - 1) << 10;
		for (int i = 0; i < 8; i++)
			p.ksel[i] = rnd() & 0xFFFFFF;
		for (u32 i = 0; i < stages; i++)
		{
			p.tevColor[i] = rnd() & 0xFFFFFF, p.tevAlpha[i] = rnd() & 0xFFFFFF;
			if (!hard)
			{
				p.tevColor[i] |= 1u << 19, p.tevAlpha[i] |= 1u << 19;
				if (i && (p.tevColor[i] >> 16 & 3) == 3) p.tevColor[i] &= ~(1u << 17);
				if (i && (p.tevAlpha[i] >> 16 & 3) == 3) p.tevAlpha[i] &= ~(1u << 17);
			}
			const u32 order = (rnd() & 7) | (rnd() % 3) << 3 | (rnd() & 1) << 6 | (rnd() % 3 == 2 ? 7 : rnd() & 1) << 7;
			p.tref[i / 2] |= order << (12 * (i & 1));
		}
		p.alphaFunc = rnd() & 3 ? 0x3F : rnd() & 0xFF;
		p.alphaRef[0] = (float)(rnd() & 255), p.alphaRef[1] = (float)(rnd() & 255);
		for (int i = 0; i < 8; i++)
			for (int k = 0; k < 4; k++)
			{
				if (i < 4)
				{
					const bool big = hard && !(rnd() & 7);
					regs[i][k] = big ? (int)(rnd() % 2048) - 1024 : rnd() & 255, konst[i][k] = rnd() & 255;
					if ((u32)regs[i][k] > 255) p.genMode |= 1u << (24 + 2 * i + (k == 3));
					p.tevReg[i][k] = regs[i][k] / 255.0f, p.konst[i][k] = konst[i][k] / 255.0f;
				}
				if (i < 2) ras[i][k] = rnd() & 255, in.col[i][k] = ras[i][k] / 255.0f;
				texel[i][k] = rnd() & 255, in.texel[i][k] = texel[i][k] / 255.0f;
				in.tex[i][k] = 1;
			}
		static const u32 fogs[6] = { 0, 2, 4, 5, 6, 7 };
		const u32 z = rnd() & 0xFFFFFF;
		p.fogMode = fogs[rnd() % 6] << 1 | (rnd() & 1);
		p.fog[0] = (rnd() & 1023) / 1024.0f;
		p.fog[1] = 0x800000;
		p.fog[2] = 1 / (float)(1u << (1 + rnd() % 3));
		p.fog[3] = (rnd() & 1023) / 1024.0f;
		for (int k = 0; k < 3; k++)
			p.fogColor[k] = (rnd() & 255) / 255.0f;
		in.pos[2] = z / 16777215.0f;
		p.zTex = rnd() & 1 ? (1 + rnd() % 2) << 2 | rnd() % 3 : 0;
		p.zTexBias = p.zTex >> 2 == 1 ? (float)(rnd() & 0xFFFFFF) : 0;
		fp_tev(&f, &p, rnd() & 3);
		if (f.overflow) { printf("too long\n"); return 1; }
		float size[8][2], got[4];
		for (int i = 0; i < 8; i++)
			size[i][0] = size[i][1] = 64;
		for (u32 i = 0; i < f.consts; i++)
		{
			float v[4];
			fp_constant(&p, size, f.at[i].id, v);
			for (int k = 0; k < 4; k++)
			{
				u32 u;
				memcpy(&u, &v[k], 4);
				f.code[f.at[i].block][k] = fp_word(u);
			}
		}
		if (f.blocks > longest) longest = f.blocks;
		const bool shown = tev(&p, regs, konst, ras, texel, want);
		const bool even = fog(&p, z, want);
		bool pass = run(&f, &in, got);
		if (!even)
			continue;
		const u32 last = p.tref[(stages - 1) / 2] >> (12 * ((stages - 1) & 1));
		if (pass && f.depth && (last >> 6 & 1))
		{
			const int *t = texel[last & 7];
			const u32 kind = p.zTex & 3, add = kind == 0 ? t[3] : kind == 1 ? t[3] << 8 | t[0] : t[0] << 16 | t[1] << 8 | t[2];
			const u32 d = (add + (u32)p.zTexBias + (p.zTex >> 2 == 1 ? z : 0)) & 0xFFFFFF;
			const float away = fabsf(out_depth * 16777215.0f - d);
			if (away > 8 && away < 16777200)
			{
				if (depths++ < 5) printf("depth %f instead of %u (kind %x)\n", out_depth * 16777215.0f, d, p.zTex);
			}
		}
		if (pass && f.alphaFunc != 7)
		{
			const int q = (int)floorf(got[3] * 255 + .5f), ref = (int)p.alphaRef[f.alphaWhich];
			pass = ((f.alphaFunc & 1) && q < ref) || ((f.alphaFunc & 2) && q == ref) || ((f.alphaFunc & 4) && q > ref);
		}
		killed += !shown;
		count[hard]++;
		int off = 0;
		for (int k = 0; k < 4; k++)
		{
			const float d = fabsf(got[k] * 255 - want[k]);
			if (!(d < 1e6f)) off = 999;
			else if (pass && (int)(d + .5f) > off) off = (int)(d + .5f);
		}
		if (off == 999 || pass != shown || off > (hard ? 24 : 12))
		{
			if (!hard && pass == shown && off != 999 && bad[0] < 5)
				printf("off by %d: colour %06x alpha %06x\n", off, p.tevColor[0], p.tevAlpha[0]);
			if (off == 999) { printf("a register was read before it was written\n"); return 1; }
			bad[hard]++;
		}
		else if (!hard && off > most) most = off;
	}
	printf("plain: %d of %d differ (largest rounding difference elsewhere %d of 255); hard: %d of %d differ\n", bad[0], count[0], most, bad[1], count[1]);
	printf("%d depths differ\n", depths);
	printf("%d pixels ended by the alpha test; longest program %u blocks\n", killed, longest);
	return depths || bad[0] * 100 > count[0] || bad[1] * 4 > count[1];
}
