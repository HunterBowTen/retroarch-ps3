/* SPDX-License-Identifier: GPL-2.0-only
 *
 * HarissaCube for the standalone PS3 player. The optional private link uses GPLv2-only HarissaCube and
 * RetroArch GPLv3, so a build of both must not be passed on. See docs/internal/gamecube-core-next.md.
 *
 * The picture is drawn on the RSX (rsx_gx.cpp) or by the engine itself, in software, which is very slow.
 * One retro_run is one field: the engine calls on_field(), which stops its processor.
 */
#include "common/cx_log.h"
#include "disc/cx_disc.h"
#include "disc/cx_disc_internal.h"
#include "gx/cx_gx.h"
#include "hw/cx_hw.h"
#include "jit/cx_jit.h"
#include "system/cx_profile.h"
#include "draw_thread.h"
#include "ps3_window.h"
#include "rsx_gx.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/systime.h>
#include <ppu-lv2.h>

#include <libretro.h>
#include <libretro_rsx.h>

#define RATE  48000
#define MAX_W 720
#define MAX_H 576

static retro_environment_t environ_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static retro_log_printf_t log_cb;

static CxSystem *sys;
static uint32_t *picture;  /* only while the RSX has none */
static uint32_t fields, field_done, line_fields, shown;
static uint64_t due;
static uint64_t t_emulate, t_picture, t_line;
static int16_t sound[2 * RATE / 10];
static unsigned sound_frames, phase;
static u64 zelda_ticks, ax_ticks, was[7];
static unsigned zelda_mails, ax_lists;
static bool boot_failed;

static void say(enum retro_log_level level, const char *fmt, ...)
{
	char text[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(text, sizeof text, fmt, ap);
	va_end(ap);
	if (log_cb)
		log_cb(level, "[GameCube] %s\n", text);
}

static void engine_log(int level, const char *line)
{
	say(level == CX_LOG_ERROR ? RETRO_LOG_ERROR : level == CX_LOG_WARN ? RETRO_LOG_WARN : RETRO_LOG_INFO, "%s", line);
}

static unsigned free_kb(void)
{
	static struct { uint32_t total, available; } m;
	lv2syscall1(352, (uint64_t)(uintptr_t)&m);
	return m.available >> 10;
}

/* ---- where the time goes ---- */

static u64 ticks(void)
{
	u64 t;
	do
		__asm__ volatile("mftb %0" : "=r"(t));
	while (!(u32)t);  /* the Cell sometimes reads the lower half as 0 */
	return t;
}

/* This core handles DSP mail synchronously on the emulation thread. */
void engine_zelda_mail(CxSystem *, u32);
void cx_zelda_mail(CxSystem *s, u32 mail)
{
	const u64 start = ticks();
	engine_zelda_mail(s, mail);
	zelda_ticks += ticks() - start;
	zelda_mails++;
}

void engine_ax_command_list(CxSystem *, u32, u32);
void cx_ax_command_list(CxSystem *s, u32 addr, u32 size)
{
	const u64 start = ticks();
	engine_ax_command_list(s, addr, size);
	ax_ticks += ticks() - start;
	ax_lists++;
}

/* Since the last call, in ms per field. "commands" holds all work of the graphics chip, drawing too; it happens while the
 * processor's code runs, so it is part of "code". */
static void profile(uint32_t n)
{
	if (zelda_mails)
		say(RETRO_LOG_INFO, "Zelda DSP: %.3f ms per field (%u messages in %u fields)",
		    (double)zelda_ticks * 1000 / sysGetTimebaseFrequency() / n, zelda_mails, n);
	if (ax_lists)
		say(RETRO_LOG_INFO, "AX DSP: %.3f ms per field (%u command lists in %u fields)",
		    (double)ax_ticks * 1000 / sysGetTimebaseFrequency() / n, ax_lists, n);
	zelda_ticks = zelda_mails = ax_ticks = ax_lists = 0;
	const CxJitStats *t = sys->jit ? &sys->jit->stats : NULL;
	const u64 now[7] = { t ? t->ticksRun : 0, t ? t->ticksCompile : 0, t ? t->ticksHelper : 0, t ? t->ticksInterp : 0,
	                     t ? t->ticksEvents : 0, sys->gpu.ticksParse, t ? t->blocksCompiled : 0 };
	float ms[7];
	for (int i = 0; i < 7; i++)
	{
		ms[i] = now[i] < was[i] ? 0 : (float)(now[i] - was[i]) * 1000 / sysGetTimebaseFrequency() / n;
		was[i] = now[i];
	}
	say(RETRO_LOG_INFO, "ms per field: code %.1f, compile %.1f, helpers %.1f, interpreter %.1f, events %.1f, commands %.1f; blocks %llu",
	    ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], (unsigned long long)now[6]);
	if (t && sys->jit->fastMem)
		say(RETRO_LOG_INFO, "fastmem: %llu accesses sent to the slow way so far (%u faults), %u sites known",
		    (unsigned long long)t->fmFaults, (unsigned)ps3_window_stats.faults, (unsigned)sys->jit->fmLearnCount);
	if (draw_thread_on())
	{
		u64 work, waited, full;
		const float tick = 1000.0f / sysGetTimebaseFrequency() / n;
		draw_thread_times(&work, &waited, &full);
		say(RETRO_LOG_INFO, "drawing thread, ms per field: at work %.1f, waited for at the end %.1f; ring full %u times", work * tick, waited * tick, (unsigned)full);
	}
	say(RETRO_LOG_INFO, "so far: pixels %llu, triangles %llu, clears %llu, copies to screen %llu, to textures %llu; pictures %llu",
	    (unsigned long long)sys->gx->pixels, (unsigned long long)sys->gx->triangles, (unsigned long long)sys->gx->clears,
	    (unsigned long long)sys->gx->xfbCopies, (unsigned long long)sys->gx->textureCopies, (unsigned long long)sys->gpu.drawDones);
	if (sys->gxBackend)
	{
		RsxGxStats r;
		const float tick = 1000.0f / sysGetTimebaseFrequency();
		rsx_gx_stats(&r);
		say(RETRO_LOG_INFO, "RSX per field: %u draws in %u batches, %u vertices and %u lists of %u, %u constants, %u copies; in all: %u to screen, %u + %u new programs (%.0f ms), %u textures read (%.0f ms), "
		    "%u draws left out, waited %.0f ms; %u textures, %u KB",
		    (unsigned)(r.draws / n), (unsigned)(r.batches / n), (unsigned)(r.vertices / n), (unsigned)(r.lists / n), (unsigned)(r.listVertices / n), (unsigned)(r.constants / n), (unsigned)(r.copies / n),
		    (unsigned)r.screens, (unsigned)r.shaders, (unsigned)r.vertexPrograms,
		    r.shaderTime * tick, (unsigned)r.uploads, r.textureTime * tick, (unsigned)r.skipped, r.waited * tick, (unsigned)r.textures, (unsigned)r.textureKb);
	}
}

/* ---- recompiler ---- */

/* Its code goes into the program's own text segment, as in NotDC: custom firmware leaves that writable
 * (docs/internal/dreamcast-core-memory.md). RPCS3 can't run it. */
#define CODE_BYTES (16u << 20)
static u8 code[CODE_BYTES] __attribute__((aligned(65536), section(".text"), used));

#define VERTEX_CODE_BYTES (512u << 10)  /* for the engine's compiler of vertex readers */
static u8 vertex_code[VERTEX_CODE_BYTES] __attribute__((aligned(65536), section(".text"), used));

static void flush(void *at, u32 bytes)
{
	const uintptr_t end = (uintptr_t)at + bytes;
	uintptr_t line = (uintptr_t)at & ~(uintptr_t)127;
	for (uintptr_t p = line; p < end; p += 128)
		__asm__ volatile("dcbst 0,%0" : : "r"(p));
	__asm__ volatile("sync");
	for (; line < end; line += 128)
		__asm__ volatile("icbi 0,%0" : : "r"(line));
	__asm__ volatile("sync; isync");
}

/* "Memory test" allocates the tables the recompiler needs and then runs the interpreter. */
static CxJit *idle_jit;
static bool option_is(const char *key, const char *value, bool otherwise)
{
	struct retro_variable v = { key, NULL };
	return environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value ? !strcmp(v.value, value) : otherwise;
}

static bool recompiler_open(void)
{
	struct retro_variable v = { "harissacube_cpu", NULL };
	const bool have = environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value;
	const bool run = have && !strcmp(v.value, "Recompiler"), test = have && !strcmp(v.value, "Memory test");
	say(RETRO_LOG_INFO, "processor: %s", run ? "recompiler" : "interpreter");
	if (!run && !test)
		return true;
	static u8 dummy[256 << 10] __attribute__((aligned(128)));  /* RPCS3 stops at a write to the text segment */
	if (cx_jit_init(sys, test ? dummy : code, test ? sizeof dummy : CODE_BYTES, flush))
		return false;
	if (test)
	{
		idle_jit = sys->jit;
		sys->jit = NULL;
		sys->bus.codeMap = NULL;
	}
	say(RETRO_LOG_INFO, "memory left with the recompiler's tables: %u KB", free_kb());
	return true;
}

/* ---- fastmem: the game's memory in a window of addresses (ps3_window.cpp) ----
 * The recompiler's code then reads and writes with no test of the address, and learns from the page faults which of
 * its accesses go to the hardware. Those sites are kept in a file for each game, as HarissaCube's own program does:
 * the next start compiles them the slow way at once. A game whose profile says "no fastmem" runs without it until it
 * has such a file, with the sites it found the slow way. */
static char sites_path[600];
static u32 sites[16384];

static u32 sites_load(CxJit *j)
{
	FILE *f = sites_path[0] ? fopen(sites_path, "rb") : NULL;
	if (!f)
		return 0;
	const u32 n = (u32)fread(sites, 4, sizeof sites / 4, f);
	fclose(f);
	if (j)
		cx_jit_fm_import(j, sites, n);
	return n;
}

static void sites_save(void)
{
	CxJit *j = sys ? sys->jit : NULL;
	if (!j || !j->fmLearnNew || !sites_path[0])
		return;
	const u32 n = cx_jit_fm_export(j, sites, sizeof sites / 4);
	FILE *f = fopen(sites_path, "wb");
	if (!f)
		return;
	fwrite(sites, 4, n, f);
	fclose(f);
	say(RETRO_LOG_INFO, "fastmem: %u hardware sites written to %s", (unsigned)n, sites_path);
}

/* What HarissaCube's own program for the Xbox 360 sets (platform/xbox360/main.cpp, StartGame) and cx_jit_init() leaves
 * off. The order counts: cx_jit_reset() makes the entry code again, which depends on some of these. */
static void recompiler_setup(const CxGameProfile *profile)
{
	CxJit *j = sys->jit;
	if (!j)
		return;
	j->polyIC = profile->polyIC;
	if (g_cxWindow && sys->bus.ram == g_cxWindow)
	{
		const u32 known = sites_load(j);
		j->fastMem = !profile->noFastmem || known;
		say(RETRO_LOG_INFO, "fastmem: %s, %u hardware sites known", j->fastMem ? "on" : "off for this game until its sites are known (the next start)", (unsigned)known);
	}
	j->checkStores = profile->codeCheck;
	if (j->checkStores == 2)
	{
		cx_jit_ck_sites(j, profile->codeSites);
		if (!j->ckSiteN)
			j->checkStores = 1;
	}
	j->downCount = 1;
	j->niFlush = 0;
	j->noHpStores = 1;
	j->lateEvents = 1;
	j->hle = 1;
	j->pollSkip = 7;
	j->pollCharge = 2048;
	j->yieldAuto = 1;
	j->yieldGap = 2000;
	cx_jit_revive_setup(j);
	cx_jit_set_pins_lr(j, 6, 1);
	j->gatherLimit = 4096;
	j->r1h = 1;
	cx_jit_reset(j);
	j->clock = ticks;
}

static void recompiler_close(void)
{
	if (idle_jit)
	{
		sys->jit = idle_jit;
		idle_jit = NULL;
	}
	cx_jit_free(sys);
	sys->jit = NULL;
}

/* ---- compressed discs, which need zlib or zstd: not yet ---- */

static CxDisc *not_yet(const char *what, char *err, size_t n)
{
	snprintf(err, n, "%s images are not supported yet: use iso or ciso", what);
	return NULL;
}
CxDisc *cx_gcz_open(CxFile *, const u8 *, u32, char *err, size_t n) { return not_yet("gcz", err, n); }
CxDisc *cx_rvz_open(CxFile *, const u8 *, u32, char *err, size_t n) { return not_yet("rvz", err, n); }
CxDisc *cx_wia_open(CxFile *, const u8 *, u32, char *err, size_t n) { return not_yet("wia", err, n); }

/* ---- picture: the game's own, 4:2:2 in its main memory ---- */

static const struct retro_hw_render_interface_rsx *rsx;

static void rsx_line(const char *line) { say(RETRO_LOG_INFO, "%s", line); }

extern int g_cxDlByAddress;  /* scripts/gamecube-core.sh */

/* If the option says so. Without it the thread that runs the game's code draws too. */
static void start_drawing_thread(void)
{
	struct retro_variable v = { "harissacube_thread", NULL };
	if (!sys->gxBackend || (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value && !strcmp(v.value, "Off")))
		return;
	struct retro_variable l = { "harissacube_lists", NULL };
	g_cxDlByAddress = !(environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &l) && l.value && !strcmp(l.value, "Copied"));
	const bool ok = draw_thread_start(sys);
	if (ok)
		say(RETRO_LOG_INFO, "a second thread draws, display lists %s", g_cxDlByAddress ? "in place" : "copied");
	else
		say(RETRO_LOG_ERROR, "no second thread for drawing");
}

static void context_destroy(void)
{
	draw_thread_stop();
	if (sys)
		sys->gxBackend = NULL;
	rsx_gx_detach();
	rsx = NULL;
}

static void context_reset(void)
{
	context_destroy();
	rsx_gx_log = rsx_line;
	if (!sys)
		return;
	if (!environ_cb(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, (void *)&rsx) || !rsx ||
	    rsx->interface_version != RETRO_HW_RENDER_INTERFACE_RSX_VERSION)
		say(RETRO_LOG_ERROR, "no RSX context");
	else if (!rsx_gx_attach(rsx->context, (u8 *)rsx->io_address + rsx->io_used, rsx->io_size - rsx->io_used, sys))
	{
		say(RETRO_LOG_ERROR, "no room for drawing on the RSX");
		rsx_gx_detach();
	}
	else
	{
		extern int g_cxGxQuadsVs;
		extern int g_cxDlCache;
		g_cxDlCache = 1;  /* display lists stay in video memory */
		g_cxGxQuadsVs = 0;  /* lines and points: transformed by the engine */
		cx_gx_vtxjit_init(sys->jit ? vertex_code : NULL, VERTEX_CODE_BYTES, flush, 0);
		sys->gxBackend = rsx_gx_backend();
		start_drawing_thread();
	}
}

static inline uint32_t level(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

/* The game has shown nothing new since the last show(). */
static bool same_picture(void)
{
	struct retro_rsx_image i;
	u32 number;
	return sys->gxBackend && rsx_gx_picture(cx_vi_xfb_top(sys) & g_cxRamMask, &i.offset, &i.pitch, &i.width, &i.height, &number) && number == shown;
}

static void show(void)
{
	u32 w, h, bytes;
	const u32 at = cx_vi_xfb_top(sys) & g_cxRamMask;
	struct retro_rsx_image image;
	if (sys->gxBackend && rsx_gx_picture(at, &image.offset, &image.pitch, &image.width, &image.height, &shown))
	{
		free(picture);
		picture = NULL;
		rsx->set_image(rsx->handle, &image);
		video_cb(RETRO_HW_FRAME_BUFFER_VALID, image.width, image.height, 0);
		return;
	}
	cx_vi_xfb_layout(sys, &w, &h, &bytes);
	if (!w || !h || w > MAX_W || h > MAX_H || at + bytes * h > CX_RAM_SIZE ||
	    (!picture && !(picture = (uint32_t *)calloc(MAX_W * MAX_H, 4))))
	{
		video_cb(NULL, 640, 480, 640 * 4);
		return;
	}
	for (u32 y = 0; y < h; y++)
	{
		const u8 *p = sys->bus.ram + at + y * bytes;
		uint32_t *to = picture + y * w;
		for (u32 x = 0; x + 1 < w; x += 2, p += 4, to += 2)
		{
			if (!(p[0] | p[1] | p[2] | p[3]))  /* never written: black, not the green that these numbers mean */
			{
				to[0] = to[1] = 0;
				continue;
			}
			const int u = p[1] - 128, v = p[3] - 128;
			const int r = 409 * v + 128, g = -100 * u - 208 * v + 128, b = 516 * u + 128;
			for (int k = 0; k < 2; k++)
			{
				const int l = (p[2 * k] - 16) * 298;
				to[k] = level((l + r) >> 8) << 16 | level((l + g) >> 8) << 8 | level((l + b) >> 8);
			}
		}
	}
	video_cb(picture, w, h, w * 4);
}

static void on_field(void *ctx, CxSystem *s)
{
	(void)ctx;
	field_done = 1;
	s->cpu.stop = 1;
}

/* ---- sound: 16-bit big-endian, 32000 or 48000 a second ---- */

static void on_sound(void *user, const u8 *samples, u32 len, u32 rate)
{
	const int16_t *in = (const int16_t *)samples;
	(void)user;
	for (u32 i = 0; i < len / 4; i++)
		for (phase += RATE; phase >= rate; phase -= rate)
			if (sound_frames < sizeof sound / 4)
			{
				sound[2 * sound_frames] = in[2 * i];
				sound[2 * sound_frames++ + 1] = in[2 * i + 1];
			}
}

/* ---- controllers ---- */

static u8 stick(int v) { v = v * 100 / 32767; return (u8)(128 + v); }

static void pads(void)
{
	static const struct { unsigned id; u16 bit; } map[] = {
		{ RETRO_DEVICE_ID_JOYPAD_LEFT, 0x0001 }, { RETRO_DEVICE_ID_JOYPAD_RIGHT, 0x0002 },
		{ RETRO_DEVICE_ID_JOYPAD_DOWN, 0x0004 }, { RETRO_DEVICE_ID_JOYPAD_UP, 0x0008 },
		{ RETRO_DEVICE_ID_JOYPAD_R, 0x0010 },  /* Z */
		{ RETRO_DEVICE_ID_JOYPAD_R2, 0x0020 }, { RETRO_DEVICE_ID_JOYPAD_L2, 0x0040 },
		{ RETRO_DEVICE_ID_JOYPAD_B, 0x0100 },  /* A, on Cross */
		{ RETRO_DEVICE_ID_JOYPAD_Y, 0x0200 },  /* B, on Square */
		{ RETRO_DEVICE_ID_JOYPAD_A, 0x0400 },  /* X, on Circle */
		{ RETRO_DEVICE_ID_JOYPAD_X, 0x0800 },  /* Y, on Triangle */
		{ RETRO_DEVICE_ID_JOYPAD_START, 0x1000 },
	};
	input_poll_cb();
	for (unsigned port = 0; port < 4; port++)
	{
		CxPadState *p = &sys->pads[port];
		u16 buttons = 0;
		for (unsigned i = 0; i < sizeof map / sizeof *map; i++)
			if (input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, map[i].id))
				buttons |= map[i].bit;
		p->connected = port == 0;
		p->buttons = buttons;
#define AXIS(stick_, axis) input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_##stick_, RETRO_DEVICE_ID_ANALOG_##axis)
		p->stickX = stick(AXIS(LEFT, X));
		p->stickY = stick(-AXIS(LEFT, Y));
		p->cX = stick(AXIS(RIGHT, X));
		p->cY = stick(-AXIS(RIGHT, Y));
		p->trigL = buttons & 0x0040 ? 255 : 0;
		p->trigR = buttons & 0x0020 ? 255 : 0;
	}
}

/* ---- libretro ---- */

void retro_set_environment(retro_environment_t cb)
{
	static const struct retro_variable options[] = {
		{ "harissacube_cpu", "Processor (restart the game); Interpreter|Recompiler|Memory test" },
		{ "harissacube_drawing", "Drawing (restart the game); RSX|Software|Off" },
		{ "harissacube_thread", "A second thread for drawing on the RSX (restart the game); On|Off" },
		{ "harissacube_lists", "Display lists for the second thread (restart the game); In place|Copied" },
		{ "harissacube_fastmem", "Memory without address tests, for the recompiler (restart the game); On|Off" },
		{ NULL, NULL },
	};
	environ_cb = cb;
	cb(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)options);
}
void retro_set_video_refresh(retro_video_refresh_t cb) { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t) {}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { input_poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb) { input_state_cb = cb; }
unsigned retro_api_version(void) { return RETRO_API_VERSION; }

void retro_init(void)
{
	struct retro_log_callback log;
	if (environ_cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log))
		log_cb = log.log;
	cx_log_set_sink(engine_log);
	cx_log_set_level(CX_LOG_INFO);
}
void retro_deinit(void) {}

void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof *info);
	info->library_name = "HarissaCube (experiment)";
	info->library_version = "test";
	info->valid_extensions = "iso|gcm|ciso";
	info->need_fullpath = true;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
	info->geometry.base_width = 640;
	info->geometry.base_height = 480;
	info->geometry.max_width = MAX_W;
	info->geometry.max_height = MAX_H;
	info->geometry.aspect_ratio = 4.0f / 3.0f;
	info->timing.fps = sys && !sys->ntsc ? 50.0 : 60000.0 / 1001.0;
	info->timing.sample_rate = RATE;
}

/* Boot clears the CPU and GPU structures, including fastFpu and the clock. */
static void after_boot(void)
{
	sys->cpu.fastFpu = 2;
	sys->gpu.clock = ticks;
	sys->onField = on_field;
	sys->audioSink = on_sound;
	sys->audioStageLen = phase = sound_frames = 0;
	fields = line_fields = field_done = shown = 0;
	zelda_ticks = zelda_mails = ax_ticks = ax_lists = 0;
	memset(was, 0, sizeof was);
	t_emulate = t_picture = 0;
	due = t_line = sysGetSystemTime();
	boot_failed = false;
}

bool retro_load_game(const struct retro_game_info *game)
{
	enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
	char err[256] = "", path[600];
	const char *dir = NULL;
	CxDisc *disc;
	if (!game || !game->path || !environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format))
		return false;
	say(RETRO_LOG_INFO, "memory left before the engine: %u KB", free_kb());
	const bool window = option_is("harissacube_cpu", "Recompiler", false) && option_is("harissacube_fastmem", "On", true);
	cx_bus_use_window(window);
	if (!(sys = (CxSystem *)calloc(1, sizeof *sys)) || cx_system_init(sys))
	{
		say(RETRO_LOG_ERROR, "not enough memory: %u KB left", free_kb());
		free(sys);
		sys = NULL;
		return false;
	}
	say(RETRO_LOG_INFO, "memory left with the engine: %u KB (its state: %u KB)", free_kb(), (unsigned)(sizeof *sys >> 10));
	if (g_cxWindow && sys->bus.ram == g_cxWindow)
		say(RETRO_LOG_INFO, "fastmem: the game's memory in a window at %08x, %u MB of addresses", (unsigned)(uintptr_t)g_cxWindow, (unsigned)(g_cxWindowSize >> 20));
	else if (window)
		say(RETRO_LOG_WARN, "fastmem: no window of addresses, the recompiler tests every access");
	if (!recompiler_open())
	{
		say(RETRO_LOG_ERROR, "no memory for the recompiler: %u KB left", free_kb());
		cx_system_free(sys);
		free(sys);
		sys = NULL;
		return false;
	}
	if (environ_cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &dir) && dir)
	{
		snprintf(path, sizeof path, "%s/gc", dir);
		cx_system_load_fonts(sys, path);
	}

	{
		struct retro_variable v = { "harissacube_drawing", NULL };
		const char *how = environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value ? v.value : "RSX";
		if (!strcmp(how, "RSX"))
		{
			static struct retro_hw_render_callback hw;
			memset(&hw, 0, sizeof hw);
			hw.context_type = RETRO_HW_CONTEXT_RSX;
			hw.context_reset = context_reset;
			hw.context_destroy = context_destroy;
			if (!environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw))
				how = "Software";
		}
		if (strcmp(how, "Software"))
			sys->softGpu = 0;  /* without a gxBackend the engine skips all drawing */
		say(RETRO_LOG_INFO, "drawing: %s", how);
	}
	disc = cx_disc_open(game->path, err, sizeof err);
	if (!disc)
		say(RETRO_LOG_ERROR, "%s: %s", game->path, err);
	else if (cx_disc_is_wii(disc))
	{
		say(RETRO_LOG_ERROR, "a Wii disc: needs 64 MB more than a PS3 has");
		cx_disc_close(disc);
	}
	else
	{
		/* Apply code-write checks before compiling even the disc loader. */
		char id[7] = {};
		if (cx_disc_read(disc, 0, (u8 *)id, 6))
			id[0] = 0;
		const CxGameProfile *profile = cx_game_profile(id);
		extern int g_cxDlCheck;
		g_cxDlCheck = profile->dlCheck ? profile->dlCheck : 8;
		sites_path[0] = 0;
		if (id[0] && environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &dir) && dir)
			snprintf(sites_path, sizeof sites_path, "%s/fastmem_%.6s.bin", dir, id);
		recompiler_setup(profile);
		if (cx_system_boot_disc(sys, disc))
		{
			say(RETRO_LOG_ERROR, "disc boot failed");
			goto fail;
		}
		after_boot();
		if (environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &dir) && dir)
		{
			snprintf(path, sizeof path, "%s/MemoryCardA.raw", dir);
			cx_memcard_insert(sys, 0, path);
		}
		say(RETRO_LOG_INFO, "running; memory left: %u KB", free_kb());
		return true;
	}
fail:
	recompiler_close();
	cx_system_free(sys);
	free(sys);
	sys = NULL;
	return false;
}

void retro_unload_game(void)
{
	if (!sys)
		return;
	cx_memcard_flush(sys, 0);
	sites_save();
	context_destroy();
	recompiler_close();
	cx_system_free(sys);
	free(sys);
	free(picture);
	picture = NULL;
	sys = NULL;
	say(RETRO_LOG_INFO, "closed; memory left: %u KB", free_kb());
}

void retro_run(void)
{
	if (boot_failed)
	{
		video_cb(NULL, 640, 480, 640 * 4);
		return;
	}
	const uint64_t t0 = sysGetSystemTime();
	uint64_t t1;
	const uint64_t field = sys->ntsc ? 16683 : 20000;
	pads();
	sound_frames = 0;
	rsx_gx_begin();
	for (int n = 0; n < 2; n++)
	{
		field_done = 0;
		for (int i = 0; i < 4 && !field_done; i++)  /* more than a field: a program that turned the picture off */
			cx_system_run(sys, 486000000 / 50);
		draw_thread_wait();
		line_fields++;
		fields++;
		/* Many games make a picture every second field. When late, don't show the same one again: that would wait for
		 * the TV once more. */
		t1 = sysGetSystemTime();
		due += field;
		if (due > t1 + field)
			due = t1 + field;
		if (due + 50000 < t1)
			due = t1 - 50000;
		if (due + field / 2 > t1 || !same_picture())
			break;
	}
	rsx_gx_end();
	t1 = sysGetSystemTime();
	show();
	if (sound_frames)
		audio_batch_cb(sound, sound_frames);
	t_emulate += t1 - t0;
	t_picture += sysGetSystemTime() - t1;
	t1 = sysGetSystemTime();
	if (t1 - t_line < 5000000)
		return;
	say(RETRO_LOG_INFO, "field %u: %.1f fields/s; ms per field: emulation %.1f, picture %.1f; pc %08x; triangles %llu; memory left %u KB",
	    (unsigned)fields, line_fields * 1e6 / (double)(t1 - t_line), t_emulate / (line_fields * 1e3), t_picture / (line_fields * 1e3), (unsigned)sys->cpu.pc,
	    (unsigned long long)sys->gx->triangles, free_kb());
	profile(line_fields);
	sites_save();
	t_line = t1;
	t_emulate = t_picture = line_fields = 0;
}

void retro_reset(void)
{
	if (!sys || !sys->disc)
		return;
	CxDisc *disc = sys->disc;
	draw_thread_stop();
	cx_memcard_flush(sys, 0);
	sys->onField = NULL;
	sys->audioSink = NULL;
	if (cx_system_boot_disc(sys, disc))
	{
		boot_failed = true;
		say(RETRO_LOG_ERROR, "disc boot failed on reset");
		return;
	}
	after_boot();
	if (sys->gxBackend)
		context_reset();
	say(RETRO_LOG_INFO, "reset complete, second thread %s", draw_thread_on() ? "on" : "off");
}

void retro_set_controller_port_device(unsigned, unsigned) {}
size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *, size_t) { return false; }
bool retro_unserialize(const void *, size_t) { return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned, bool, const char *) {}
bool retro_load_game_special(unsigned, const struct retro_game_info *, size_t) { return false; }
unsigned retro_get_region(void) { return sys && !sys->ntsc ? RETRO_REGION_PAL : RETRO_REGION_NTSC; }
void *retro_get_memory_data(unsigned id) { return id == RETRO_MEMORY_SYSTEM_RAM && sys ? sys->bus.ram : NULL; }
size_t retro_get_memory_size(unsigned id) { return id == RETRO_MEMORY_SYSTEM_RAM && sys ? CX_RAM_SIZE : 0; }
