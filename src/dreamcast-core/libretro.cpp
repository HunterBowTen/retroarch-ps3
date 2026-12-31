/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * NotDC's Dreamcast engine as a libretro core: see docs/internal/dreamcast-core-next.md and
 * patches/cores/NotDC-PS3, whose Makefile.libretro builds it. Replaces NotDC's ps3/ps3_main.cpp,
 * ps3_menu.cpp, ps3_ui.cpp and ps3_shot.cpp (GPLv3).
 *
 * NotDC's processor loop runs until something stops it, and goes on where it was when it is called again. At
 * the start of each vertical blank NotDC asks whether its menu shall open: here that question stops the loop.
 * So one retro_run is one field, all on the frontend's thread.
 */
#include "types.h"
#include "config/config.h"
#include "dc/dc.h"
#include "dc/mem/sh4_mem.h"
#include "dc/sh4/sh4_if.h"
#include "plugins/plugin_manager.h"
#include "ps3/ps3_audio.h"
#include "ps3/ps3_cheats.h"
#include "ps3/ps3_gdasync.h"
#include "ps3/ps3_jitmem.h"
#include "ps3/ps3_menu.h"
#include "ps3/ps3_phase.h"
#include "ps3/ps3_presets.h"
#include "ps3/ps3_shot.h"
#include "ps3/ps3_ui.h"
#include "ps3_timebase.h"
#include "dc_pad_bits.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/systime.h>
#include <sysutil/sysutil.h>
#include <ppu-lv2.h>

#include <libretro.h>
#include <libretro_rsx.h>
#include "core.h"

#define RATE 48000
#define PORTS 4
#ifndef NOTDC_COMMIT
#define NOTDC_COMMIT "unknown"   /* set by Makefile.libretro (patches/cores/NotDC-PS3) */
#endif

static retro_environment_t environ_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static retro_log_printf_t log_cb;
static struct retro_rumble_interface rumble;

static const struct retro_hw_render_interface_rsx *rsx;
static bool loaded, started, attached;
static uint32_t fields, pictures;
static uint64_t t_emulate, t_frontend, t_line;
static char vmu_dir[256];

/* What NotDC's other files want from the ones that are replaced. */
uint64_t ps3_timebase_hz = 79800000u;
char selectedFilePath[512];
int g_udp_log;
int EmuMain(int argc, char *argv[]);
bool InitRenderer();
void TermRenderer();
void ps3_input_init();
void ps3_rumble_stop(void);
void mem_SaveFlash();
void dc_core_wait_drawn(void);  /* added to ps3_rend.cpp by patches/cores/NotDC-PS3 */
extern u32 spg_VblankCountTotal;

extern "C" void bm_Reset() {}

static void say(enum retro_log_level level, const char *fmt, ...)
{
	char text[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(text, sizeof text, fmt, ap);
	va_end(ap);
	if (log_cb)
		log_cb(level, "[Dreamcast] %s\n", text);
}

/* ---- NotDC's printf ---- */

static int put(const char *fmt, va_list ap)
{
	static char line[1024];
	static size_t at;
	char text[1024];
	int n;
	n = vsnprintf(text, sizeof text, fmt, ap);
	/* Once per field here, once per game in NotDC. The text, not fmt: GCC turns some printf() into puts(). */
	if (!strncmp(text, "recSh4: starting", 16) || !strncmp(text, "[jit] main loop", 15) || !strncmp(text, "Sh4: accuracy", 13))
		return 0;
	for (const char *p = text; *p; p++)
	{
		if (*p != '\n' && at < sizeof line - 1)
		{
			line[at++] = *p;
			continue;
		}
		line[at] = 0;
		if (at && log_cb)
			log_cb(RETRO_LOG_INFO, "[NotDC] %s\n", line);
		at = 0;
	}
	return n;
}

extern "C" int dc_printf(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int n = put(fmt, ap);
	va_end(ap);
	return n;
}
extern "C" int dc_vprintf(const char *fmt, va_list ap) { return put(fmt, ap); }
extern "C" int dc_puts(const char *s) { return dc_printf("%s\n", s); }
extern "C" int dc_putchar(int c) { return dc_printf("%c", c), c; }
extern "C" int ps3_log_vprintf(const char *fmt, va_list ap) { return put(fmt, ap); }
extern "C" int ps3_log_printf(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int n = put(fmt, ap);
	va_end(ap);
	return n;
}

/* ---- os_*, as in ps3_main.cpp ---- */

int os_GetFile(char *name, char *parse, u32 flags)
{
	const char *dot = strrchr(selectedFilePath, '.');
	(void)parse, (void)flags;
	if (!selectedFilePath[0] || (dot && !strcasecmp(dot, ".elf")))
		return false;
	strcpy(name, selectedFilePath);
	return true;
}

double os_GetSeconds()
{
	static u64 t0;
	const u64 now = gettime();
	if (!t0)
		t0 = now;
	return (double)(now - t0) / (double)ps3_timebase_hz;
}

int os_msgbox(const wchar *text, unsigned int type)
{
	(void)type;
	say(RETRO_LOG_WARN, "%s", text);
	return 0;
}

extern "C" int ps3_exit_pending() { return 0; }
extern "C" void ps3_close_game() {}
extern "C" int ps3_local_offset_seconds()
{
	s32 zone = 0, summer = 0;
	if (sysUtilGetSystemParamInt(SYSUTIL_SYSTEMPARAM_ID_TIMEZONE, &zone) || zone < -720 || zone > 840)
		zone = 0;
	if (sysUtilGetSystemParamInt(SYSUTIL_SYSTEMPARAM_ID_SUMMERTIME, &summer) || summer < 0 || summer > 120)
		summer = 0;
	return (zone + (summer == 1 ? 60 : summer)) * 60;
}

/* Where the memory cards are (maple_devs.cpp, changed by patches/cores/NotDC-PS3). */
extern "C" const char *dc_vmu_dir(void) { return vmu_dir; }

/* ---- the menu and its text: the frontend has its own ---- */

void ps3_menu_request(void) {}
void ps3_menu_ingame(void) {}
/* Asked at the start of each vertical blank: the field ends here. */
bool ps3_menu_pending(void)
{
	sh4_cpu.Stop();
	return false;
}

int ps3ui_init(void) { return 0; }
void ps3ui_term(void) {}
void ps3ui_screen(float *w, float *h) { *w = 640; *h = 480; }
int ps3ui_begin(u32) { return 0; }
void ps3ui_end(void) {}
int ps3ui_overlay_begin(void) { return 0; }
void ps3ui_overlay_end(void) {}
void ps3ui_rect(float, float, float, float, u32) {}
int ps3ui_icon(int, float, float, float) { return 0; }
void ps3ui_text(float, float, int, u32, const char *) {}
void ps3ui_textf(float, float, int, u32, const char *, ...) {}
float ps3ui_text_w(int, const char *) { return 0; }
float ps3ui_cap_h(int) { return 0; }
bool ps3shot_save(const u32 *, u32, u32, char *, size_t) { return false; }

extern "C" {
volatile unsigned g_sh4_phase = PH_GUEST, g_sh4_phase_seq, g_rend_phase = PH_IDLE, g_rend_phase_seq;
const char *const g_sh4_phase_name[PH_PHASE_COUNT] = {
	"guest", "decode", "render", "beginframe", "draw", "endframe", "rtt", "readback", "tex", "vblank", "idle", "tadecode", "present"
};
}

/* ---- settings ---- */

static bool option(const char *key, const char *value)
{
	struct retro_variable var = { key, NULL };
	return environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var) && var.value && !strcmp(var.value, value);
}

/* NotDC.cfg holds every setting with the value of the day it was written: a file from an older core would keep the better
 * defaults of a newer NotDC away for good (how the sound processor's writes are ordered, for one). So a file that another
 * NotDC commit wrote is set aside, as NotDC.cfg.old, and this core starts from NotDC's defaults. Before cfgOpen(). */
static void settings_renew(void)
{
	static char text[128 * 1024];
	char *path = GetEmuPath("NotDC.cfg"), old[1100];
	FILE *f = fopen(path, "rb");
	if (f)
	{
		const size_t n = fread(text, 1, sizeof text - 1, f);
		fclose(f);
		text[n] = 0;
		if (!strstr(text, "\nNotDC.Commit=" NOTDC_COMMIT "\n"))
		{
			snprintf(old, sizeof old, "%s.old", path);
			remove(old);
			if (rename(path, old))
				remove(path);
			say(RETRO_LOG_INFO, "NotDC.cfg was written by another NotDC: set aside, this one's defaults apply");
		}
	}
	free(path);
}

/* NotDC keeps its own settings in NotDC.cfg beside the BIOS. What the frontend does now is off here. */
static void settings_apply(void)
{
	const bool rec = !option("notdc_cpu", "Interpreter"), spu = !option("notdc_spu", "Off");
	char commit[32];
	ps3_presets_load();
	cfgLoadStr("retrorsx", "NotDC.Commit", commit, "");
	if (strcmp(commit, NOTDC_COMMIT))
		cfgSaveStr("retrorsx", "NotDC.Commit", NOTDC_COMMIT);  /* writes the file, for settings_renew() at the next start */
	g_speed_limiter_preset = 0;
	g_audio_buffers_preset = 0;
	g_frame_hold_preset = 0;
	g_fps_overlay_preset = 0;
	g_vmu_screen_preset = 0;
	g_modem_preset = 0;
	g_sound_thread_preset = 0;
	g_jit_exit_preset = 1;      /* the processor loop returns when it is stopped */
	g_drop_policy_preset = 2;   /* wait for the drawing, drop nothing */
	g_player_count = PORTS;
	g_dynarec_preset = rec;
	g_arm7_jit_preset = rec ? g_arm7_jit_preset : 0;
	g_render_thread_preset = option("notdc_render_thread", "On");
	/* NotDC's default since December 2026: the recompiler reads and writes main memory without a check, in a window of
	 * addresses where anything else faults once. Off: with the check, as before. */
	if (option("notdc_page_fault", "Off") && g_jit_fastmem_preset == 2)
		g_jit_fastmem_preset = 1;
	if (!spu)
		g_spe_bell_preset = g_spe_draw_preset = g_spe_build_preset = g_spe_tex_preset = g_spe_texdec_preset =
		    g_spe_fbconv_preset = g_spe_aica_preset = g_spe_aica_snd_preset = g_spe_aica_dsp_preset = g_spe_arm7_preset = 0;
	say(RETRO_LOG_INFO, "NotDC %s; processor: %s; SPUs: %s; drawing thread: %s; memory by page fault: %s", NOTDC_COMMIT,
	    rec ? "recompiler" : "interpreter", spu ? "on" : "off", g_render_thread_preset ? "on" : "off",
	    g_jit_fastmem_preset == 2 ? "on" : "off");
}

/* ---- picture ---- */

static void context_destroy(void)
{
	if (!attached)
		return;
	if (started)
	{
		dc_core_wait_drawn();
		TermRenderer();
	}
	dc_video_detach();
	attached = false;
	rsx = NULL;
}

static void context_reset(void)
{
	context_destroy();
	if (!environ_cb(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, (void *)&rsx) || !rsx ||
	    rsx->interface_version != RETRO_HW_RENDER_INTERFACE_RSX_VERSION)
	{
		say(RETRO_LOG_ERROR, "no RSX context");
		return;
	}
	const bool big = option("notdc_resolution", "960x720");
	attached = dc_video_attach(rsx->context, (u8 *)rsx->io_address + rsx->io_used, rsx->io_size - rsx->io_used, big ? 960 : 640, big ? 720 : 480);
	if (!attached)
		say(RETRO_LOG_ERROR, "no room for the drawing code in the frontend's buffer");
	else if (started)
		InitRenderer();
}

static void show(void)
{
	static u32 black[320 * 240];
	struct retro_rsx_image image;
	const uint64_t t = sysGetSystemTime();
	if (attached && dc_video_image(&image.offset, &image.pitch, &image.width, &image.height))
	{
		rsx->set_image(rsx->handle, &image);
		video_cb(RETRO_HW_FRAME_BUFFER_VALID, image.width, image.height, 0);
	}
	else
		video_cb(black, 320, 240, 320 * 4);
	t_frontend += sysGetSystemTime() - t;
}

/* ---- pads ---- */

static int axis(unsigned port, unsigned index, unsigned id)
{
	const int v = input_state_cb(port, RETRO_DEVICE_ANALOG, index, id) / 256;
	return v < -128 ? -128 : v > 127 ? 127 : v;
}

static uint8_t trigger(unsigned port, unsigned id, unsigned digital)
{
	int v = input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, id) / 128;
	if (input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, digital) || (!v && input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, id)))
		v = 255;
	return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
}

static unsigned device[PORTS] = { RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD };

static void read_pads(void)
{
	static const struct { unsigned id; uint16_t bit; } map[] = {
		{ RETRO_DEVICE_ID_JOYPAD_B, key_CONT_A },             { RETRO_DEVICE_ID_JOYPAD_A, key_CONT_B },
		{ RETRO_DEVICE_ID_JOYPAD_Y, key_CONT_X },             { RETRO_DEVICE_ID_JOYPAD_X, key_CONT_Y },
		{ RETRO_DEVICE_ID_JOYPAD_START, key_CONT_START },     { RETRO_DEVICE_ID_JOYPAD_UP, key_CONT_DPAD_UP },
		{ RETRO_DEVICE_ID_JOYPAD_DOWN, key_CONT_DPAD_DOWN },  { RETRO_DEVICE_ID_JOYPAD_LEFT, key_CONT_DPAD_LEFT },
		{ RETRO_DEVICE_ID_JOYPAD_RIGHT, key_CONT_DPAD_RIGHT },
	};
	input_poll_cb();
	for (unsigned p = 0; p < PORTS; p++)
	{
		struct dc_pad pad = {};
		uint16_t strength;
		for (size_t i = 0; i < sizeof map / sizeof map[0]; i++)
			if (input_state_cb(p, RETRO_DEVICE_JOYPAD, 0, map[i].id))
				pad.buttons |= map[i].bit;
		/* L1 and R1 are the triggers at full travel, as in NotDC */
		pad.lt = trigger(p, RETRO_DEVICE_ID_JOYPAD_L2, RETRO_DEVICE_ID_JOYPAD_L);
		pad.rt = trigger(p, RETRO_DEVICE_ID_JOYPAD_R2, RETRO_DEVICE_ID_JOYPAD_R);
		pad.x = axis(p, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X);
		pad.y = axis(p, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y);
		pad.rx = axis(p, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X);
		pad.ry = axis(p, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y);
		dc_input_set(p, device[p] != RETRO_DEVICE_NONE, &pad);
		if (rumble.set_rumble_state && dc_input_rumble(p, &strength))
			rumble.set_rumble_state(p, RETRO_RUMBLE_STRONG, strength);
	}
}

/* ---- libretro ---- */

void retro_set_environment(retro_environment_t cb)
{
	static const struct retro_variable vars[] = {
		{ "notdc_cpu", "Processor (applies when a game starts); Recompiler|Interpreter" },
		{ "notdc_spu", "SPUs (applies when a game starts); On|Off" },
		{ "notdc_render_thread", "Drawing thread (applies when a game starts); Off|On" },
		{ "notdc_resolution", "Picture (applies when a game starts); 640x480|960x720" },
		{ "notdc_page_fault", "Memory access by page fault (applies when a game starts); On|Off" },
		{ NULL, NULL },
	};
	struct retro_log_callback log;
	environ_cb = cb;
	if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log))
		log_cb = log.log;
	cb(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)vars);
}
void retro_set_video_refresh(retro_video_refresh_t cb) { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { (void)cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { input_poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb) { input_state_cb = cb; }
void retro_set_controller_port_device(unsigned port, unsigned dev) { if (port < PORTS) device[port] = dev; }
unsigned retro_api_version(void) { return RETRO_API_VERSION; }
unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
void retro_init(void) {}
void retro_deinit(void) {}

void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof *info);
	info->library_name = "NotDC";
	info->library_version = "0.8.3";
	info->valid_extensions = "gdi|cue|cdi|chd|mds|nrg|elf";
	info->need_fullpath = true;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
	memset(info, 0, sizeof *info);
	info->geometry.base_width = 640;
	info->geometry.base_height = 480;
	info->geometry.max_width = 960;
	info->geometry.max_height = 720;
	info->geometry.aspect_ratio = 4.0f / 3.0f;
	info->timing.fps = 60000.0 / 1001.0;
	info->timing.sample_rate = RATE;
}

static bool exists(const char *path)
{
	struct stat st;
	return !stat(path, &st);
}

static bool is_elf(const char *path)
{
	const char *dot = strrchr(path, '.');
	return dot && !strcasecmp(dot, ".elf");
}

/* The folder of dc_boot.bin, with a slash at its end: RetroArch's system folder, else NotDC's own.
 * NotDC also keeps its settings and the console's flash memory there. */
static bool bios_folder(char *to, size_t size)
{
	static const char *const own = "/dev_hdd0/data/NotDC/data/";
	const char *sys = NULL;
	char file[300];
	to[0] = 0;
	if (environ_cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, (void *)&sys) && sys)
	{
		snprintf(to, size, "%s/dc/", sys);
		snprintf(file, sizeof file, "%sdc_boot.bin", to);
		if (exists(file))
			return true;
	}
	snprintf(file, sizeof file, "%sdc_boot.bin", own);
	if (!exists(file))
		return false;  /* "to" stays RetroArch's */
	snprintf(to, size, "%s", own);
	return true;
}

static void message(const char *text)
{
	struct retro_message m = { text, 480 };
	say(RETRO_LOG_ERROR, "%s", text);
	environ_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &m);
}

bool retro_load_game(const struct retro_game_info *game)
{
	static struct retro_hw_render_callback hw;
	enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;
	char folder[256];
	const char *saves = NULL;

	if (!game || !game->path || !environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt))
		return false;
	if (!bios_folder(folder, sizeof folder) && !is_elf(game->path))
	{
		message("Dreamcast: the BIOS is missing. Copy dc_boot.bin to system/dc");
		return false;
	}
	mkdir(folder, 0777);
	say(RETRO_LOG_INFO, "BIOS folder: %s", folder);
	SetApplicationPath(folder);
	if (environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, (void *)&saves) && saves)
		snprintf(vmu_dir, sizeof vmu_dir, "%s", saves);
	else
		snprintf(vmu_dir, sizeof vmu_dir, "%s", folder);
	snprintf(selectedFilePath, sizeof selectedFilePath, "%s", game->path);
	environ_cb(RETRO_ENVIRONMENT_GET_RUMBLE_INTERFACE, &rumble);

	memset(&hw, 0, sizeof hw);
	hw.context_type = RETRO_HW_CONTEXT_RSX;
	hw.context_reset = context_reset;
	hw.context_destroy = context_destroy;
	if (!environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw))
	{
		message("Dreamcast: this video driver can't share the RSX");
		return false;
	}
	ps3_timebase_hz = sysGetTimebaseFrequency();
	fields = pictures = 0;
	loaded = true;
	return true;
}

/* Asks the kernel how it mapped a page (sys_memory_get_page_attribute); reads nothing and writes nothing there. */
static void log_page(const char *what, const void *at)
{
	static struct { uint64_t attribute, access; uint32_t page_size, pad; } a;
	memset(&a, 0, sizeof a);
	lv2syscall2(351, (uint64_t)(uintptr_t)at, (uint64_t)(uintptr_t)&a);
	const int rc = (int)p1;
	say(RETRO_LOG_INFO, "page of %s at %08x: rc %08x, attribute %llx, access %llx, size %x", what,
	    (unsigned)(uintptr_t)at, rc, (unsigned long long)a.attribute, (unsigned long long)a.access, a.page_size);
}

extern u8 CodeCache[];  /* the recompiler's, in the program's text segment (driver.cpp) */

/* The first field: the renderer needs the RSX context, which comes after retro_load_game. */
static bool start(void)
{
	static char name[] = "notdc";
	char *av[] = { name, NULL };
	int rv;
	if (!attached)
		return false;
	ps3_input_init();
	ps3_audio_init();
	settings_renew();
	if (!cfgOpen())
		say(RETRO_LOG_WARN, "no settings file, NotDC's defaults");
	settings_apply();
	log_page("the code cache", CodeCache);
	log_page("the program", (const void *)(uintptr_t)ps3_opd_entry((void *)EmuMain));
	log_page("data", &attached);
	log_page("constants", "constants");
	ps3_cheats_load(selectedFilePath);
	rv = EmuMain(1, av);  /* returns after a field, as ps3_menu_pending() stops the processor */
	started = IsDCInited();
	say(started ? RETRO_LOG_INFO : RETRO_LOG_ERROR, "start: %d, %s", rv, started ? "running" : "failed");
	return started;
}

/* Last: sh4_registers.h makes a macro of the name r. */
#include "dc/sh4/sh4_registers.h"
#undef r
static u32 dc_pc(void) { return next_pc; }

static unsigned free_kb(void)
{
	static struct { uint32_t total, available; } m;
	lv2syscall1(352, (uint64_t)(uintptr_t)&m);
	return m.available >> 10;
}

static void log_times(void)
{
	const uint64_t now = sysGetSystemTime();
	const double n = 60.0 * 1000.0;
	say(RETRO_LOG_INFO, "field %u: %.1f fields/s, %u pictures; ms per field: emulation %.2f, frontend %.2f; pc %08x; memory left %u KB",
	    (unsigned)fields, t_line ? 60e6 / (double)(now - t_line) : 0.0, (unsigned)(dc_video_frames() - pictures), (double)t_emulate / n,
	    (double)t_frontend / n, (unsigned)dc_pc(), free_kb());
	pictures = dc_video_frames();
	t_line = now;
	t_emulate = t_frontend = 0;
}

void retro_run(void)
{
	static int16_t sound[2 * 2048];
	uint64_t t;
	uint32_t n;
	if (!loaded)
		return;
	read_pads();
	t = sysGetSystemTime();
	if (started)
	{
		/* The guest's rounding mode must not reach the frontend; the recompiler puts it back by itself. */
		sh4_cpu.Run();
		__asm__ volatile("mtfsfi 7,0" ::: "memory");
	}
	else if (!start())
	{
		loaded = false;
		message("Dreamcast: could not start");
		environ_cb(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
		return;
	}
	/* The command queue is the frontend's from here. */
	dc_core_wait_drawn();
	t_emulate += sysGetSystemTime() - t;
	show();
	while ((n = dc_audio_take(sound, 2048)))
		audio_batch_cb(sound, n);
	if (++fields % 60 == 0)
		log_times();
}

void retro_reset(void)
{
	if (!started)
		return;
	/* As when the console is switched on. After a "manual" reset of the processor alone a real BIOS asks the hardware for
	 * this one (SB_SFRES = 0x7611) and waits for it in an endless loop: NotDC resets only the peripherals then. */
	mem_SaveFlash();
	Reset_DC(false);
}

void retro_unload_game(void)
{
	loaded = false;
	if (started)
	{
		ps3_rumble_stop();
		dc_core_wait_drawn();
		gda_stop();
		Term_DC();
		ps3_audio_term();
	}
	started = false;
	context_destroy();
}

size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *data, size_t size) { (void)data; (void)size; return false; }
bool retro_unserialize(const void *data, size_t size) { (void)data; (void)size; return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) { (void)index; (void)enabled; (void)code; }
void *retro_get_memory_data(unsigned id) { return started && id == RETRO_MEMORY_SYSTEM_RAM ? mem_b.data : NULL; }
size_t retro_get_memory_size(unsigned id) { return started && id == RETRO_MEMORY_SYSTEM_RAM ? mem_b.size : 0; }
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num)
{
	(void)type; (void)info; (void)num;
	return false;
}
