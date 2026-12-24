/* The part of a GameCube disc that loads the program (made by scripts/gamecube-core-testdisc.py). */
typedef unsigned u32;
static u32 step;
static void init(void (*report)(const char *, ...)) { report("RetroRSX test disc\n"); step = 0; }
static int load(u32 *to, u32 *size, u32 *from)
{
	if (step++) return 0;
	*to = 0x80003100 + 0x100000; *size = PROGRAM_SIZE; *from = 0x10000;
	return 1;
}
static u32 done(void) { return 0x80003100 + 0x100000; }
__attribute__((section(".text.first"))) void entry(u32 *a, u32 *b, u32 *c) { *a = (u32)init; *b = (u32)load; *c = (u32)done; }
