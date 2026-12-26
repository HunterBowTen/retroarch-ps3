/* A GameCube program for tests: a turning triangle drawn by the graphics chip, and a square that moves and takes its
 * colour from the controller. It writes the hardware's registers itself. */
typedef unsigned u32; typedef unsigned short u16; typedef unsigned char u8;
#define R16(a) (*(volatile u16 *)(0xCC000000 + (a)))
#define R32(a) (*(volatile u32 *)(0xCC000000 + (a)))
#define G8(v)  (*(volatile u8 *)0xCC008000 = (v))
#define G16(v) (*(volatile u16 *)0xCC008000 = (v))
#define G32(v) (*(volatile u32 *)0xCC008000 = (v))
#define GF(v)  (*(volatile float *)0xCC008000 = (v))
#define FIFO 0x00600000u
#define FIFO_SIZE 0x40000u
static const u32 xfb[2] = { 0x00700000, 0x00800000 };

int main(void);
__asm__(".section .text.first,\"ax\"\n.globl _start\n_start: lis 1,0x8040\n li 0,0\n stw 0,0(1)\n mfmsr 3\n ori 3,3,0x2000\n mtmsr 3\n b main\n.text");

static void bp(u32 v) { G8(0x61); G32(v); }
static void cp(u8 r, u32 v) { G8(0x08); G8(r); G32(v); }
static void xf(u32 at, u32 n) { G8(0x10); G32((n - 1) << 16 | at); }
static void xf1(u32 at, u32 v) { xf(at, 1); G32(v); }
static void vertex(float x, float y, u32 c) { GF(x); GF(y); GF(0.0f); G32(c); }

static float sine(float a)
{
	float s;
	while (a > 3.14159265f) a -= 6.2831853f;
	s = a * a;
	return a * (1.0f - s * (1 / 6.0f - s * (1 / 120.0f - s * (1 / 5040.0f - s / 362880.0f))));
}

static void video(u32 at)
{
	R32(0x2000 + 0x1C) = at;
	R32(0x2000 + 0x24) = at + 1280;
}

int main(void)
{
	u32 frame = 0, i;
	__asm__("mtspr 921,%0" : : "r"(0x0C008000));
	/* NTSC, 640x480 in two fields */
	R16(0x2000) = 0x0F06; R32(0x2004) = 0x476901AD; R32(0x2008) = 0x02EA5140;
	R32(0x200C) = 0x00030018; R32(0x2010) = 0x00020019; R32(0x2014) = 0x410C410C; R32(0x2018) = 0x40ED40ED;
	R16(0x2048) = 0x2850; R16(0x204A) = 0x0100; R16(0x2070) = 640; R16(0x206C) = 0;
	video(xfb[0]);
	R16(0x2002) = 0x0001;
	R32(0x6400) = 0x00400300; R32(0x6430) = 0x00F70280 | 0x80; R32(0x6438) = 0x80000000;

	R16(0x02) = 0;
	R32(0x300C) = FIFO; R32(0x3010) = FIFO + FIFO_SIZE - 32; R32(0x3014) = FIFO;
#define CP32(at, v) (R16(at) = (u16)(v), R16((at) + 2) = (v) >> 16)
	CP32(0x20, FIFO); CP32(0x24, FIFO + FIFO_SIZE - 32); CP32(0x28, FIFO_SIZE - 0x4000); CP32(0x2C, 0x8000);
	CP32(0x30, 0); CP32(0x34, FIFO); CP32(0x38, FIFO);
	R16(0x04) = 3;
	R16(0x02) = 0x0011;

	for (;; frame++)
	{
		const float a = (frame % 360) * 0.0174533f, third = 2.0943951f;
		const u32 pad = R32(0x6404), low = R32(0x6408), to = xfb[frame & 1];
		const float x = (int)(frame % 200) * 0.008f - 0.8f, y = -0.75f;
		const u32 colour = pad & 0x01000000 ? 0xFF3030FF : pad & 0x00080000 ? 0xFFFF00FF : 0x00FFFFFF;
		(void)low;
		bp(0x00000010); bp(0x20156156);
		bp(0x21000000 | (342 + 639) << 12 | (342 + 479)); bp(0x59000000 | 171 << 10 | 171);
		bp(0x40000017); bp(0x41000018); bp(0x43000000); bp(0x28000000);
		bp(0xC008FFFA); bp(0xC108FFD0); bp(0xF33F0000);
		for (i = 0; i < 4; i++) { bp(0xF6000004 + (i << 25)); bp(0xF700000E + (i << 25)); }
		xf1(0x1008, 1); xf1(0x1009, 1); xf1(0x100E, 1); xf1(0x1010, 1); xf1(0x103F, 0); xf1(0x1018, 0); xf1(0x1019, 0);
		xf(0x101A, 6); GF(320); GF(-240); GF(16777215); GF(342 + 320); GF(342 + 240); GF(16777215);
		xf(0x1020, 7); GF(0.75f); GF(0); GF(1); GF(0); GF(0); GF(-0.5f); G32(1);
		xf(0, 12); for (i = 0; i < 12; i++) GF(i % 5 ? 0.0f : 1.0f);
		cp(0x30, 0); cp(0x40, 0); cp(0x50, 1 << 9 | 1 << 13); cp(0x60, 0); cp(0x70, 1 | 4 << 1 | 1 << 13 | 5 << 14);
		G8(0x90); G16(3);
		vertex(0.7f * sine(a), 0.7f * sine(a + 1.5707963f), 0xFF0000FF);
		vertex(0.7f * sine(a + third), 0.7f * sine(a + third + 1.5707963f), 0x00FF00FF);
		vertex(0.7f * sine(a + 2 * third), 0.7f * sine(a + 2 * third + 1.5707963f), 0x0000FFFF);
		G8(0x80); G16(4);
		vertex(x, y, colour); vertex(x + 0.15f, y, colour); vertex(x + 0.15f, y - 0.15f, colour); vertex(x, y - 0.15f, colour);
		bp(0x53595000); bp(0x54000015); bp(0x49000000); bp(0x4A000000 | 479 << 10 | 639);
		bp(0x4B000000 | to >> 5); bp(0x4D000000 | 1280 >> 5); bp(0x4E000100);
		bp(0x4F00FF20); bp(0x50004060); bp(0x51FFFFFF); bp(0x52004803); bp(0x45000002);
		for (i = 0; i < 32; i++) G8(0);
		__asm__("sync");
		while ((R16(0x202C) & 0x7FF) > 100) {}
		while ((R16(0x202C) & 0x7FF) <= 200) {}
		video(to);
	}
}
