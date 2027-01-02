/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The Nintendo 64 core's controllers, accessories and cartridge clock: see scripts/n64-pads-test.sh.
 * A small frontend that runs src/n64-core/libretro.c with the test program of n64-core-testrom.py --pads, and reads
 * from the N64's memory the answers that the program got. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <libretro.h>

#include "core/bus.h"
#include "core/rtc.h"
#include "core/save.h"

#define OLD_SIZE 296960  /* the save file before the clock */

#define CHECK(x) do { if (!(x)) { printf("FAILED, line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct { const char *key, *value; } options[32];
static int option_count;
static bool changed, loud;
static unsigned motor[4][2];
static uint16_t buttons[4];
static int16_t stick_x[4];
static const struct retro_controller_info *ports;
static const char *rom;

static void set(const char *key, const char *value)
{
	int i;
	for (i = 0; i < option_count && strcmp(options[i].key, key); i++)
		;
	options[i].key = key;
	options[i].value = value;
	option_count += i == option_count;
	changed = true;
}

static bool rumble(unsigned port, enum retro_rumble_effect effect, uint16_t strength)
{
	motor[port][effect] = strength;
	return true;
}

static void say(enum retro_log_level level, const char *fmt, ...)
{
	va_list ap;
	(void)level;
	va_start(ap, fmt);
	if (loud)
		vprintf(fmt, ap);
	va_end(ap);
}

static bool environment(unsigned cmd, void *data)
{
	int i;
	switch (cmd) {
	case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
		((struct retro_log_callback *)data)->log = say;
		return true;
	case RETRO_ENVIRONMENT_SET_VARIABLES: {
		const struct retro_variable *v;
		for (v = data; v->key; v++) {  /* the first choice is the default */
			char *first = strdup(strstr(v->value, "; ") + 2);
			first[strcspn(first, "|")] = 0;
			set(v->key, first);
		}
		return true;
	}
	case RETRO_ENVIRONMENT_GET_VARIABLE: {
		struct retro_variable *v = data;
		for (i = 0; i < option_count; i++)
			if (!strcmp(options[i].key, v->key)) {
				v->value = options[i].value;
				return true;
			}
		return false;
	}
	case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
		*(bool *)data = changed;
		changed = false;
		return true;
	case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
		ports = data;
		return true;
	case RETRO_ENVIRONMENT_GET_RUMBLE_INTERFACE:
		((struct retro_rumble_interface *)data)->set_rumble_state = rumble;
		return true;
	case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
		return true;
	}
	return false;  /* no RSX: the core draws in software */
}

static void video(const void *data, unsigned w, unsigned h, size_t pitch) { (void)data; (void)w; (void)h; (void)pitch; }
static size_t audio(const int16_t *data, size_t frames) { (void)data; return frames; }
static void poll(void) {}

static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id)
{
	if (device == RETRO_DEVICE_JOYPAD)
		return buttons[port] >> id & 1;
	return index == RETRO_DEVICE_INDEX_ANALOG_LEFT && id == RETRO_DEVICE_ID_ANALOG_X ? stick_x[port] : 0;
}

static void run(int fields)
{
	while (fields--)
		retro_run();
}

static void *save_data(void) { return retro_get_memory_data(RETRO_MEMORY_SAVE_RAM); }

/* As RetroArch: a file shorter than the core's memory fills its first part. */
static void load(const void *file, size_t bytes)
{
	struct retro_game_info game = { rom, NULL, 0, NULL };
	CHECK(retro_load_game(&game));
	if (file)
		memcpy(save_data(), file, bytes);
}

/* The program's exchanges, in the order of pads_program(): two at the start, six for each controller, the clock. */
static const uint8_t *answer(int n)
{
	return (const uint8_t *)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) + 0x300000 + 64 * n;
}
static const uint8_t *pad(int port, int n) { return answer(2 + 6 * port + n); }
static const uint8_t *clock_time(void) { return answer(28) + 8; }

/* What the program sees in each port: C and R the paks, 0 an empty controller, - no controller. */
static const char *seen(void)
{
	static char text[5];
	int i;
	for (i = 0; i < 4; i++) {
		const uint8_t *status = pad(i, 0) + 7, *probe = pad(i, 2);
		text[i] = status[0] == 0x83 ? '-' : status[0] != 3 || status[2] != 5 || status[3] ? '?' :
		          status[4] == 2 ? '0' : status[4] != 1 || probe[8] != probe[39] ? '?' :
		          probe[8] == 0x80 ? 'R' : probe[8] == 0 ? 'C' : '?';
	}
	return text;
}

static uint32_t mark(int port)
{
	const uint8_t *p = pad(port, 4) + 8;
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void until_motor(bool on)
{
	int i;
	for (i = 0; i < 1000 && !motor[0][0] == on; i++)
		retro_run();
	CHECK(!motor[0][0] != on && motor[0][0] == motor[0][1]);
}

/* ---- the clock alone, against the C library ---- */

static int64_t host_time;
static int64_t host_now(void) { return host_time; }
static uint8_t bcd(int v) { return (uint8_t)(v / 10 << 4 | v % 10); }

static void test_clock(void)
{
	static const uint8_t info[] = { 6 }, read_time[] = { 7, 2 }, read_control[] = { 7, 0 }, short_write[] = { 8, 2, 0 };
	static const uint8_t stop[10] = { 8, 0, 0, 4 }, go[10] = { 8, 0, 3, 0 };
	uint8_t write_time[10] = { 8, 2 }, r[16], before[9];
	struct salsa64_rtc rtc;
	salsa64_rtc_init(&rtc, host_now);
	CHECK(salsa64_rtc_joybus(&rtc, info, 1, r) == 3 && r[0] == 0 && r[1] == 0x10 && r[2] == 0);
	CHECK(salsa64_rtc_joybus(&rtc, short_write, 3, r) == -1);
	for (host_time = -2208988800LL; host_time < 4102444800LL; host_time += 86400 * 3 / 2 + 7919) {  /* 1900 to 2099 */
		time_t t = (time_t)host_time;
		struct tm *m = gmtime(&t);
		rtc.offset = 0;
		CHECK(salsa64_rtc_joybus(&rtc, read_time, 2, r) == 9);
		CHECK(r[0] == bcd(m->tm_sec) && r[1] == bcd(m->tm_min) && r[2] == (0x80 | bcd(m->tm_hour)) && r[3] == bcd(m->tm_mday));
		CHECK(r[4] == m->tm_wday && r[5] == bcd(m->tm_mon + 1) && r[6] == bcd(m->tm_year % 100) && r[7] == m->tm_year / 100 && !r[8]);
		memcpy(write_time + 2, r, 8);
		rtc.offset = 12345;
		CHECK(salsa64_rtc_joybus(&rtc, stop, 10, r) == 1 && r[0] == 0x80);
		CHECK(salsa64_rtc_joybus(&rtc, write_time, 10, r) == 1 && r[0] == 0x80);
		CHECK(salsa64_rtc_joybus(&rtc, go, 10, r) == 1 && r[0] == 0 && rtc.offset == 0);
	}
	host_time = 1798848000;
	salsa64_rtc_joybus(&rtc, write_time, 10, r);
	CHECK(rtc.offset == 0);  /* write-protected */
	salsa64_rtc_joybus(&rtc, stop, 10, r);
	salsa64_rtc_joybus(&rtc, read_time, 2, before);
	host_time += 100;
	memcpy(write_time, (const uint8_t[]){ 8, 2, 0, 0, 0x92, 0x29, 1, 0x02, 0x99, 0 }, 10);  /* 29 February 1999 */
	salsa64_rtc_joybus(&rtc, write_time, 10, r);
	salsa64_rtc_joybus(&rtc, read_time, 2, r);
	CHECK(!memcmp(before, r, 9) && r[8] == 0x80);  /* stopped, and no such day */
	CHECK(salsa64_rtc_joybus(&rtc, read_control, 2, r) == 9 && r[0] == 0 && r[1] == 4);
	salsa64_rtc_joybus(&rtc, go, 10, r);
	CHECK(rtc.offset == -100);  /* the time it stood still is lost */
}

/* The clock and an EEPROM answer on the same channel. */
static void test_eeprom_beside_clock(void)
{
	static struct salsa64_bus bus;
	static struct salsa64_save save;
	static struct salsa64_rtc rtc;
	int with_clock;
	salsa64_save_init(&save, SALSA64_SAVE_EEPROM_4K);
	salsa64_rtc_init(&rtc, host_now);
	bus.save = &save;
	for (with_clock = 0; with_clock < 2; with_clock++) {
		static const uint8_t ask[] = { 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0xFE }, ask_clock[] = { 0, 0, 0, 0, 1, 3, 6, 0, 0, 0, 0xFE };
		bus.rtc = with_clock ? &rtc : NULL;
		memcpy(bus.pif_ram, ask, sizeof ask);
		bus.pif_ram[63] = 1;
		salsa64_pif_written(&bus);
		salsa64_pif_execute(&bus);
		CHECK(bus.pif_ram[5] == 3 && bus.pif_ram[8] == 0x80);
		memcpy(bus.pif_ram, ask_clock, sizeof ask_clock);
		bus.pif_ram[63] = 1;
		salsa64_pif_written(&bus);
		salsa64_pif_execute(&bus);
		CHECK(with_clock ? bus.pif_ram[5] == 3 && bus.pif_ram[8] == 0x10 : bus.pif_ram[5] == 0x83);
	}
}

int main(int argc, char **argv)
{
	static uint8_t old[OLD_SIZE], file[OLD_SIZE + 64];
	size_t size;
	int i;

	rom = argv[1];
	loud = argc > 2;
	test_clock();
	test_eeprom_beside_clock();
	puts("clock: right");

	retro_set_environment(environment);
	retro_set_video_refresh(video);
	retro_set_audio_sample_batch(audio);
	retro_set_input_poll(poll);
	retro_set_input_state(input);
	retro_init();
	for (i = 0; ports && ports[i].types; i++)
		;
	CHECK(i == 4);

	load(NULL, 0);
	size = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
	CHECK(size == OLD_SIZE + 8);
	run(60);
	CHECK(!strcmp(seen(), "C000") && mark(0) == 1);
	run(200);
	CHECK(!motor[0][0]);  /* a Controller Pak has no motor */
	puts("defaults: right");

	buttons[1] = 1 << RETRO_DEVICE_ID_JOYPAD_B;
	stick_x[2] = 32767;
	buttons[3] = 1 << RETRO_DEVICE_ID_JOYPAD_L2;
	run(10);
	CHECK(!pad(0, 3)[8] && pad(1, 3)[8] == 0x80 && pad(2, 3)[10] == 80 && pad(3, 3)[8] == 0x20);
	memset(buttons, 0, sizeof buttons);
	stick_x[2] = 0;
	retro_set_controller_port_device(1, RETRO_DEVICE_NONE);
	run(10);
	CHECK(!strcmp(seen(), "C-00"));
	retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);
	run(10);
	CHECK(!strcmp(seen(), "C000"));
	puts("four controllers: right");

	set("salsa64_pak1", "Rumble Pak");
	run(10);
	CHECK(!strcmp(seen(), "0000"));  /* pulled out, the other one not in yet */
	run(40);
	CHECK(!strcmp(seen(), "R000"));
	until_motor(true);
	until_motor(false);
	until_motor(true);
	set("salsa64_pak1", "Controller Pak");
	run(1);
	CHECK(!motor[0][0]);
	run(50);
	CHECK(!strcmp(seen(), "C000") && mark(0) == 1);
	set("salsa64_pak1", "Rumble Pak");
	run(50);
	until_motor(true);
	retro_set_controller_port_device(0, RETRO_DEVICE_NONE);
	run(1);
	CHECK(!motor[0][0]);
	retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
	until_motor(true);
	retro_reset();
	CHECK(!motor[0][0]);
	run(60);
	CHECK(!strcmp(seen(), "R000"));
	until_motor(true);
	memcpy(old, save_data(), OLD_SIZE);
	retro_unload_game();
	CHECK(!motor[0][0] && !motor[0][1]);
	puts("swap and Rumble Pak: right");

	set("salsa64_pak1", "Controller Pak");
	load(NULL, 0);
	run(2);  /* in them the program writes to the Controller Pak */
	set("salsa64_pak1", "Rumble Pak");
	run(40);
	CHECK(!strcmp(seen(), "C000"));
	run(70);
	CHECK(!strcmp(seen(), "R000"));
	retro_unload_game();
	puts("no swap right after a save: right");

	load(old, OLD_SIZE);  /* a file from before the clock, started with the Rumble Pak */
	run(60);
	CHECK(!strcmp(seen(), "R000") && !memcmp(save_data(), old, OLD_SIZE));
	retro_unload_game();
	set("salsa64_pak1", "Controller Pak");
	set("salsa64_pak2", "Controller Pak");
	set("salsa64_pak3", "Rumble Pak");
	set("salsa64_pak4", "None");
	load(old, OLD_SIZE);
	run(60);
	CHECK(!strcmp(seen(), "CCR0") && mark(0) == 2);
	CHECK(clock_time()[7] == 1 && clock_time()[6] != 0);  /* this century, not 2000 */
	puts("old save file: right");

	buttons[0] = 1 << RETRO_DEVICE_ID_JOYPAD_START;
	run(5);
	buttons[0] = 0;
	run(5);
	CHECK(clock_time()[6] == 0x99 && clock_time()[7] == 0 && clock_time()[8] == 0);
	memcpy(file, save_data(), size);
	retro_unload_game();
	load(file, size);
	run(60);
	CHECK(clock_time()[6] == 0x99 && clock_time()[7] == 0);
	retro_reset();
	run(60);
	CHECK(clock_time()[6] == 0x99);
	retro_unload_game();
	memset(file + OLD_SIZE, 0xFF, 8);
	file[OLD_SIZE + 7] = file[OLD_SIZE] = 0x7F;  /* another core's longer file */
	load(file, size);
	run(60);
	CHECK(clock_time()[7] == 1 && clock_time()[6] != 0);
	retro_unload_game();
	puts("the clock the game set: kept");
	return 0;
}
