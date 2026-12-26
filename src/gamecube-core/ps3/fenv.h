/* SPDX-License-Identifier: GPL-2.0-only
 * What the engine needs of <fenv.h> and std::fma, which PSL1GHT lacks: straight to the processor's FPSCR. */
#ifndef GAMECUBE_CORE_FENV_H
#define GAMECUBE_CORE_FENV_H
#include <stdint.h>
enum { FE_TONEAREST, FE_TOWARDZERO, FE_UPWARD, FE_DOWNWARD };
#define FE_INVALID    0x20000000
#define FE_OVERFLOW   0x10000000
#define FE_UNDERFLOW  0x08000000
#define FE_DIVBYZERO  0x04000000
#define FE_INEXACT    0x02000000
#define FE_ALL_EXCEPT 0x3E000000
typedef union { double d; uint64_t u; } fpscr_t;
static inline uint32_t fpscr_get(void)
{
	fpscr_t v;
	__asm__ volatile("mffs %0" : "=f"(v.d));
	return (uint32_t)v.u;
}
static inline void fpscr_set(uint32_t to)
{
	fpscr_t v;
	v.u = to;
	__asm__ volatile("mtfsf 0xff,%0" : : "f"(v.d));
}
static inline int fesetround(int mode)
{
	fpscr_set((fpscr_get() & ~3u) | (uint32_t)mode);
	return 0;
}
static inline int fetestexcept(int which) { return (int)(fpscr_get() & (uint32_t)which); }
/* The summary bit of "invalid" follows from its detailed bits, and FX from all of them: clear those too. */
static inline int feclearexcept(int which) { (void)which; fpscr_set(fpscr_get() & 0xFFu); return 0; }

#ifdef __cplusplus
namespace std
{
static inline double fma(double a, double b, double c)
{
	double r;
	__asm__("fmadd %0,%1,%2,%3" : "=f"(r) : "f"(a), "f"(b), "f"(c));
	return r;
}
}
#endif
#endif
