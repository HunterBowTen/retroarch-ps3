/* The Dreamcast core's choice of region, language and TV system for a disc (NotDC's dc/flash_fix.cpp with patches
 * 0003 and 0004), on a flash built in memory: run it through scripts/dreamcast-flash-test.sh. */
#include <string.h>
#include "types.h"
#include "dc/mem/sh4_mem.h"
#include "dc/flash_fix.h"

static u8 image[0x20000];
FlashArray flash_b = { image, sizeof(image) };
int g_broadcast_preset, g_bios_lang_preset, g_flash_defaults_preset = 1, g_console_id_preset, g_modem_preset;

enum { FACTORY_A = 0x1a000, FACTORY_B = 0x1a0a0, REGION = 2, LANG = 3, BROADCAST = 4 };
static int failed;

static void check(const char* name, bool ok)
{
	failed += !ok;
	fprintf(stderr, "%s%s\n", ok ? "ok    " : "FAIL  ", name);
}

/* Both copies of a factory byte, or '!' when they differ. */
static char fact(int at)
{
	return image[FACTORY_A + at] == image[FACTORY_B + at] ? (char)image[FACTORY_A + at] : '!';
}

/* The language of the newest system block: the user partition is at 0x1c000, 64-byte blocks, id 5. */
static int syscfg_lang()
{
	int lang = -1;
	for (u32 id = 1; id < 254; id++)
	{
		const u8* b = &image[0x1c000 + id * 64];
		if (b[0] == 5 && b[1] == 0)
			lang = b[7];
	}
	return lang;
}

/* A console switched on with a flash file of this region, language and TV system, the rows as given. */
static void power_on(const char* file, int broadcast_row, int lang_row)
{
	g_broadcast_preset = broadcast_row;
	g_bios_lang_preset = lang_row;
	dc_flash_build();
	for (int at = REGION; at <= BROADCAST; at++)
		image[FACTORY_A + at] = image[FACTORY_B + at] = (u8)file[at - REGION];
	dc_flash_set_time(0x12345678);
	dc_flash_fixup(0x12345678);
}

/* What the emulator does around the write of dc_flash_wb.bin; returns the three bytes the file got. */
static const char* save()
{
	static char got[4];
	dc_flash_restore_region();
	for (int at = REGION; at <= BROADCAST; at++)
		got[at - REGION] = fact(at);
	dc_flash_reapply_region();
	return got;
}

int main()
{
	enum { OWN = 0, NTSC = 1, PAL = 2, DISC = 3 };
	static u8 before[sizeof(image)];

	power_on("111", DISC, 0);
	memcpy(before, image, sizeof(image));
	dc_flash_set_region(" U      ");
	check("PAL flash file, a disc of the USA: NTSC, region kept", fact(BROADCAST) == '0' && fact(REGION) == '1');
	dc_flash_restore_region();
	check("the save gets the flash file's own bytes, all of them", !memcmp(before, image, sizeof(image)));
	dc_flash_reapply_region();
	check("after the save the console still has NTSC", fact(BROADCAST) == '0');
	check("a second save: the file's own PAL again, the console's NTSC again",
	      !strcmp(save(), "111") && fact(BROADCAST) == '0');

	power_on("111", DISC, 0);
	dc_flash_set_region("JUE     ");
	check("PAL flash file, a disc of all three areas: NTSC", fact(BROADCAST) == '0' && fact(REGION) == '1');

	power_on("211", DISC, 0);
	dc_flash_set_region("J       ");
	check("European flash file, a disc of Japan: NTSC, region Japan", fact(BROADCAST) == '0' && fact(REGION) == '0');
	check("its save: the file stays European and PAL, the console Japanese and NTSC",
	      !strcmp(save(), "211") && fact(BROADCAST) == '0' && fact(REGION) == '0');

	power_on("110", DISC, 0);
	dc_flash_set_region("  E     ");
	check("NTSC flash file of the USA, a disc of Europe alone: PAL, region Europe",
	      fact(BROADCAST) == '1' && fact(REGION) == '2');
	check("its save: the file stays NTSC and USA, the console PAL and Europe",
	      !strcmp(save(), "110") && fact(BROADCAST) == '1' && fact(REGION) == '2');

	power_on("211", DISC, 0);
	dc_flash_set_region("  E     ");
	check("European flash file, a disc of Europe alone: PAL as the file has it", fact(BROADCAST) == '1' && fact(REGION) == '2');

	power_on("211", DISC, 0);
	dc_flash_set_region("        ");
	check("a disc that lists no area: the flash file's own values", fact(BROADCAST) == '1' && fact(REGION) == '2');

	power_on("111", PAL, 0);
	dc_flash_set_region(" U      ");
	check("Broadcast PAL wins over a disc of the USA", fact(BROADCAST) == '1');
	check("and stays over a save", !strcmp(save(), "111") && fact(BROADCAST) == '1');

	power_on("211", NTSC, 0);
	dc_flash_set_region("  E     ");
	check("Broadcast NTSC wins over a disc of Europe alone", fact(BROADCAST) == '0');
	check("and stays over a save", !strcmp(save(), "211") && fact(BROADCAST) == '0');

	power_on("111", OWN, 0);
	dc_flash_set_region(" U      ");
	check("Broadcast of the flash file: PAL stays for a disc of the USA", fact(BROADCAST) == '1');

	power_on("110", DISC, 0);
	dc_flash_set_region("JUE     ");
	dc_flash_disc_broadcast("T46605D 80");
	check("a disc on the list of those that need PAL: PAL", fact(BROADCAST) == '1');
	check("and stays over a save", !strcmp(save(), "110") && fact(BROADCAST) == '1');

	power_on("111", DISC, 3);
	dc_flash_set_region(" U      ");
	check("BIOS Language German: the console's language", fact(LANG) == '2' && syscfg_lang() == 2);
	dc_flash_restore_region();
	check("its save: the file keeps its own language", fact(LANG) == '1' && syscfg_lang() == 1);
	dc_flash_reapply_region();
	check("after the save the console is German again", fact(LANG) == '2' && syscfg_lang() == 2);
	check("a second save the same", !strcmp(save(), "111") && fact(LANG) == '2' && syscfg_lang() == 2);

	fprintf(stderr, "%d failed\n", failed);
	return failed != 0;
}
