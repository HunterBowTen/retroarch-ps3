/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * EXPERIMENT: Salsa64's Nintendo 64 engine as a libretro core. Not built by scripts/build.sh and
 * not in any release: see docs/internal/n64-core-memory.md and scripts/n64-core.sh.
 *
 * The processor runs in the engine's recompiler (N64_REC) where the console gives it memory to
 * run code from (code_cache.c), else in its interpreter ("slow mode"). 3D is drawn by the RSX through
 * RetroArch's context (libretro_rsx.h), or by the engine's software rasteriser where that is not to be
 * had. The display lists and sound are worked out on the PPU: no SPU code. One retro_run is one N64
 * video field.
 */
#include <errno.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <libretro.h>

#include "core/boot.h"
#include "core/mempak.h"
#include "core/n64.h"
#include "core/rom.h"
#include "core/rompg.h"
#include "core/rtc.h"
#include "core/save.h"
#include "host/raster.h"
#include "rsp/audio/backend.h"
#include "rsp/gfx/backend.h"
#include "rsp/gfx/hle.h"

#include "game_file.h"

#ifdef N64_REC
#include "cpu/rec.h"
#include "code_cache.h"
#endif

#ifdef N64_RSX
#include <libretro_rsx.h>

#include "rdp/rdp.h"
#include "rsx.h"
#endif

#define AUDIO_RATE   48000
#define AUDIO_FRAMES 4096
#define MAX_W        640
#define MAX_H        576
#define VTX_BYTES    (4u << 20)
#define CMD_BYTES    (1536u << 10)
#define TEX_BYTES    (4u << 20)
#define CACHE_BYTES  (4u << 20)
/* A bigger game stays on the drive, and its last used 32 MB in memory. */
#define WHOLE_MAX    (32u << 20)
#define PAGES_BYTES  (32u << 20)
#define PAGES_AHEAD  8

static retro_environment_t environ_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static retro_log_printf_t log_cb;

static struct salsa64_n64 n64;
static struct salsa64_gfx_sync gfx_sync;
static struct salsa64_audio_sync aud_sync;
static struct gfx_state *gfx_st;
static struct aud_state *aud_st;
static uint8_t *rdram, *rom, *vtx_buf, *cmd_buf, *tex_buf, *cache_buf;
static uint32_t rom_bytes, gfx_tasks, fields;
static uint64_t cycles;
static bool loaded;
static enum salsa64_tv_type tv;  /* the game's: 50 Hz or 60 */

#ifdef N64_RSX
#define RSX_W 640
#define RSX_H 480
static const struct retro_hw_render_interface_rsx *rsx;
static bool rsx_wanted, rsx_ready;
#endif

static uint32_t frame[MAX_W * MAX_H];
static int16_t audio[AUDIO_FRAMES * 2];
static uint32_t audio_n, audio_pos;  /* audio_pos: place between two source samples, 16.16 */

int salsa64_gfx_trace_now;  /* the rasteriser reads it; the runner's debug traces are not here */

/* Where the time goes, for the log: microseconds since the last line. */
static uint64_t t_emulate, t_lists, t_draw, t_frontend, t_line;

#ifdef __PSL1GHT__
#include <ppu-lv2.h>
#include <sys/systime.h>
static uint64_t now_us(void) { return sysGetSystemTime(); }
/* KB the program can still get, beside what its heap already holds. */
static unsigned free_kb(void)
{
	static struct { uint32_t total, available; } m;
	lv2syscall1(352, (uint64_t)(uintptr_t)&m);
	return m.available >> 10;
}
/* The console's clock as its owner set it, in seconds since 1970: lv2 has UTC, the time zone and summer time apart. */
static int64_t local_time(void)
{
	static u64 sec, nsec;
	static int32_t zone, summer;  /* minutes */
	sysGetCurrentTime(&sec, &nsec);
	lv2syscall2(144, (uint64_t)(uintptr_t)&zone, (uint64_t)(uintptr_t)&summer);
	return (int64_t)sec + 60 * ((int64_t)zone + summer);
}
#else
static uint64_t now_us(void) { return 0; }
static unsigned free_kb(void) { return 0; }
static int64_t local_time(void) { return time(NULL); }
#endif

static void say(enum retro_log_level level, const char *fmt, ...)
{
	char text[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(text, sizeof text, fmt, ap);
	va_end(ap);
	if (log_cb)
		log_cb(level, "[N64] %s\n", text);
}

/* ---- graphics: the engine's display list code, then its software rasteriser ---- */

static bool software_buffers(void)
{
	if (!vtx_buf)
		vtx_buf = memalign(128, VTX_BYTES);
	if (!cmd_buf)
		cmd_buf = memalign(128, CMD_BYTES);
	if (!tex_buf)
		tex_buf = memalign(128, TEX_BYTES);
	if (!cache_buf && (cache_buf = memalign(128, CACHE_BYTES)))
		memset(cache_buf, 0, CACHE_BYTES);
	return vtx_buf && cmd_buf && tex_buf && cache_buf;
}

static void gfx_acquire_buffers(void *ctx, struct gfx_job *job)
{
	(void)ctx;
#ifdef N64_RSX
	if (rsx_ready) {
		const struct salsa64_gfx_sink *to = salsa64_rdp_sink();
		to->acquire(to->ctx, job);
		job->flags |= GFX_JOB_AFFINE_CHAIN;
		return;
	}
#endif
	job->vtx_ea = (uint64_t)(uintptr_t)vtx_buf;
	job->vtx_cap = VTX_BYTES;
	job->cmd_ea = (uint64_t)(uintptr_t)cmd_buf;
	job->cmd_cap = CMD_BYTES;
	job->tex_ea = (uint64_t)(uintptr_t)tex_buf;
	job->tex_cap = TEX_BYTES;
	job->cache_ea = (uint64_t)(uintptr_t)cache_buf;
	job->cache_cap = CACHE_BYTES;
	job->task = gfx_tasks + 1;
	job->done_task = gfx_tasks;
	if (job->flags & GFX_JOB_DPC_CONT) {
		job->task = gfx_tasks;
		job->done_task = gfx_tasks - 1;
	}
	job->flags |= GFX_JOB_FBTEX | GFX_JOB_AFFINE_CHAIN;
}

/* The engine works out the display list between acquire and done. */
static void gfx_acquire(void *ctx, struct gfx_job *job)
{
	gfx_acquire_buffers(ctx, job);
	t_lists -= now_us();
}

static struct gfx_result last_list;
extern unsigned n64_left_out;  /* left_out.c */
static bool left_out_said;

static void gfx_done(void *ctx, const struct gfx_job *job, const struct gfx_result *res)
{
	t_lists += now_us();
	last_list = *res;
	(void)ctx;
	if (!(job->flags & GFX_JOB_DPC_CONT))
		gfx_tasks++;
#ifdef N64_RSX
	if (rsx_ready) {
		const struct salsa64_gfx_sink *to = salsa64_rdp_sink();
		uint64_t t = now_us();
		to->done(to->ctx, job, res);
		salsa64_rdp_flush(~0u);
		t_draw += now_us() - t;
		return;
	}
#endif
	raster_field = n64.bus.vi.fields;
	raster_task(job, res);
}

static void rdram_written(void *ctx, uint32_t pa, uint32_t len)
{
	(void)ctx;
#ifdef N64_RSX
	if (rsx_ready) {
		salsa64_rdp_rdram_written(pa, len, n64.bus.rsp.busy == SALSA64_TASK_GFX);
		return;
	}
#endif
	raster_rdram_written(pa, len, gfx_tasks + (n64.bus.rsp.busy == SALSA64_TASK_GFX ? 1u : 0u));
}

/* ---- sound: the N64's rate, which games change, to one fixed rate ---- */

static void audio_push(void *ctx, const uint8_t *samples, uint32_t bytes, uint32_t rate_hz, uint64_t cycle)
{
	uint32_t n = bytes / 4, step;
	(void)ctx;
	(void)cycle;
	if (!n || !rate_hz)
		return;
	step = (uint32_t)(((uint64_t)rate_hz << 16) / AUDIO_RATE);
	for (; (audio_pos >> 16) < n && audio_n < AUDIO_FRAMES; audio_pos += step, audio_n++) {
		const uint8_t *s = samples + 4 * (audio_pos >> 16);
		audio[2 * audio_n]     = (int16_t)(s[0] << 8 | s[1]);
		audio[2 * audio_n + 1] = (int16_t)(s[2] << 8 | s[3]);
	}
	audio_pos = (audio_pos >> 16) >= n ? audio_pos - (n << 16) : 0;
}

/* ---- picture ---- */

#ifdef N64_RSX
/* Salsa64 draws on a second thread, which this wakes. Here the one thread does it on the spot. */
static void draw_now(void)
{
	salsa64_rdp_flush(~0u);
}

static void rsx_log(const char *fmt, ...)
{
	char text[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(text, sizeof text, fmt, ap);
	va_end(ap);
	say(RETRO_LOG_INFO, "rdp: %s", text);
}

static void context_destroy(void)
{
	if (rsx_ready) {
		salsa64_rdp_core_end();
		rsxkit_core_detach();
	}
	rsx_ready = false;
	rsx = NULL;
}

/* ---- core options ---- */

static rsxkit_view view = { RSXKIT_SCALE_FIT, RSXKIT_FILTER_LINEAR, 4.0f / 3.0f };
static struct salsa64_overscan crop;  /* in pixels of the N64's picture, each side */
static bool wide;

static const char *option(const char *key)
{
	struct retro_variable var = { key, NULL };
	return environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var) && var.value ? var.value : "";
}

static void geometry(struct retro_game_geometry *g)
{
	g->base_width = 320;
	g->base_height = 240;
	g->max_width = MAX_W;
	g->max_height = MAX_H;
	g->aspect_ratio = wide ? 16.0f / 9.0f : 4.0f / 3.0f;
}

/* The options that apply while a game runs. The picture is always drawn 4:3 into our image: 16:9 only tells
 * the frontend to stretch it, as the Salsa64 application does. */
static void options_read(bool tell)
{
	const char *c = option("salsa64_crop");
	bool was = wide;
	view.filter = strcmp(option("salsa64_filter"), "Sharp") ? RSXKIT_FILTER_LINEAR : RSXKIT_FILTER_NEAREST;
	crop.left = crop.right = !strcmp(c, "Small") ? 4 : !strcmp(c, "Medium") ? 8 : !strcmp(c, "Large") ? 12 : 0;
	crop.top = crop.bottom = crop.left * 3 / 4;
	wide = !strcmp(option("salsa64_aspect"), "16:9");
	if (tell && wide != was) {
		struct retro_game_geometry g;
		geometry(&g);
		environ_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &g);
	}
}

static void context_reset(void)
{
	int rc = -1;
	bool shared = false;
	context_destroy();
	if (environ_cb(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, (void *)&rsx) && rsx &&
	    rsx->interface_version == RETRO_HW_RENDER_INTERFACE_RSX_VERSION &&
	    !(rc = rsxkit_core_attach(rsx->context, RSX_W, RSX_H)) &&
	    (rc = salsa64_rdp_core_begin((uint8_t *)rsx->io_address + rsx->io_used, rsx->io_size - rsx->io_used,
	                                 strcmp(option("salsa64_scale"), "320x240") ? 0 : 1, &shared)))
		rsxkit_core_detach();
	rsx_ready = !rc;
	if (rsx_ready) {
		salsa64_rdp_set_log(rsx_log);
		salsa64_rdp_set_memory(rdram, SALSA64_RDRAM_MAX, draw_now);
		salsa64_rdp_affine_shade(true);
		salsa64_rdp_target_alpha(true);
		say(RETRO_LOG_INFO, "drawing with the RSX, scale %u, %s", (unsigned)salsa64_rdp_scale(NULL),
		    shared ? "in the frontend's buffer" : "in a buffer of its own");
	} else {
		say(RETRO_LOG_WARN, "no RSX drawing (%d): software", rc);
		software_buffers();
	}
}

/* A game may start its next picture in the buffer the VI still shows, and move the VI to the other buffer
 * only later: Donkey Kong 64 draws at the start of the second field of each buffer. With one picture a field
 * and the drawing done at once, the new picture would be on screen before the older one in the other buffer:
 * all that moves shakes. So a buffer redrawn while the VI stays on it keeps its last picture on screen until
 * the VI moves. A game with one buffer never moves it: after HOLD_FIELDS it is shown as drawn. */
#define HOLD_FIELDS 8

static bool show_rsx(const struct salsa64_vi_frame *f)
{
	static struct retro_rsx_image image = { 0, 0, RSX_W, RSX_H }, part;
	static rsxkit_rect shown;
	static uint32_t last_origin, held;
	static bool have_image, redrawn, as_drawn;
	struct salsa64_rdp_present_info p;
	rsxkit_rect r;
	bool hold = false;

	salsa64_rdp_vi(f);
	salsa64_rdp_present_draw(false);
	if (!salsa64_rdp_present(f, n64.bus.vi.fields, &view, &crop, &r) || !salsa64_rdp_last_present(&p)) {
		have_image = false;
		return false;
	}
	if (f->origin != last_origin || !have_image) {
		last_origin = f->origin;
		redrawn = as_drawn = false;
		held = 0;
	} else if (!as_drawn) {
		if (!p.age)
			redrawn = true;
		if (redrawn && ++held > HOLD_FIELDS)
			as_drawn = true;
		hold = redrawn && !as_drawn;
	}
	if (!hold) {
		rsxkit_core_frame_begin();
		if (!salsa64_rdp_present_again(&view, &crop, &r)) {
			have_image = false;
			return false;
		}
		rsxkit_core_frame_image(&image.offset, &image.pitch);
		have_image = true;
		shown = r;
	}
	/* The engine draws a cropped picture smaller, with a black frame. The frontend gets only the part with the
	 * picture, so it fills the screen. */
	part = image;
	if (crop.left && shown.x >= 0 && shown.y >= 0 && shown.w && shown.h && shown.x + shown.w <= RSX_W && shown.y + shown.h <= RSX_H) {
		part.offset += (uint32_t)shown.y * image.pitch + (uint32_t)shown.x * 4;
		part.width = shown.w;
		part.height = shown.h;
	}
	rsx->set_image(rsx->handle, &part);
	t_frontend -= now_us();
	video_cb(RETRO_HW_FRAME_BUFFER_VALID, part.width, part.height, 0);
	t_frontend += now_us();
	return true;
}
#endif

static void show_software(void)
{
	struct salsa64_vi_frame f;
	uint32_t w, h, x, y, tw = 0;
	const uint32_t *img;

	if (!salsa64_vi_frame(&n64.bus, &f) || !f.width || !f.height) {
		memset(frame, 0, 320 * 240 * 4);
		video_cb(frame, 320, 240, 320 * 4);
		return;
	}
#ifdef N64_RSX
	if (rsx_ready) {
		if (show_rsx(&f))
			return;
	} else
#endif
	raster_vi(&f);
	img = gfx_tasks ? raster_image(f.origin, &tw) : NULL;
	if (img) {
		video_cb(img, RASTER_W, RASTER_H, RASTER_W * 4);
		return;
	}
	w = f.width < MAX_W ? f.width : MAX_W;
	h = f.height < MAX_H ? f.height : MAX_H;
	for (y = 0; y < h; y++) {
		uint32_t at = f.origin + y * f.stride;
		uint32_t *out = frame + y * w;
		if (at + w * f.bpp > n64.bus.rdram_size)
			break;
		for (x = 0; x < w; x++) {
			const uint8_t *p = rdram + at + x * f.bpp;
			if (f.bpp == 4)
				out[x] = (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
			else {
				uint32_t c = (uint32_t)p[0] << 8 | p[1];
				uint32_t r = c >> 11, g = c >> 6 & 31, b = c >> 1 & 31;
				out[x] = (r << 3 | r >> 2) << 16 | (g << 3 | g >> 2) << 8 | (b << 3 | b >> 2);
			}
		}
	}
	video_cb(frame, w, h, w * 4);
}

static void show(void)
{
	show_software();
#ifdef N64_RSX
	if (rsx_ready)
		rsxkit_core_frontend_drew();
#endif
}

/* ---- recompiler ---- */

#ifdef N64_REC
static struct salsa64_rec *rec;

static bool rec_wanted(void)
{
	struct retro_variable var = { "salsa64_cpu", NULL };
	return !environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var) || !var.value || strcmp(var.value, "Interpreter");
}

static void rec_stop(void)
{
	if (rec)
		salsa64_rec_detach(rec);
}

static void rec_start(void)
{
	static char marker[512];
	const char *dir = NULL;
	char how[256];
	void *cache;
	size_t bytes = 0;
	bool on = false;
	rec_stop();
	if (!rec_wanted()) {
		say(RETRO_LOG_INFO, "processor: interpreter (core option)");
		return;
	}
	if (environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, (void *)&dir) && dir)
		snprintf(marker, sizeof marker, "%s/n64-recompiler-test.txt", dir);
	cache = code_cache_open(&bytes, marker[0] ? marker : NULL, how, sizeof how);
	say(cache ? RETRO_LOG_INFO : RETRO_LOG_WARN, "code cache: %s", how);
	if (cache && !rec && (rec = memalign(128, sizeof *rec)))
		memset(rec, 0, sizeof *rec);
	if (cache && rec) {
		rec->opts = SALSA64_REC_OPT_PIN | SALSA64_REC_OPT_JTC;  /* as in the application */
		on = salsa64_rec_init(rec, &n64.cpu, cache, bytes);
	}
	say(on ? RETRO_LOG_INFO : RETRO_LOG_WARN, "processor: %s (tables %u KB)", on ? "recompiler" : "interpreter",
	    rec ? (unsigned)(sizeof *rec >> 10) : 0);
}
#endif

/* ---- game saves ---- */

/* RetroArch reads this after retro_load_game and writes it to the .srm file (its autosave setting, and when
 * the game closes). The parts lie as in the Mupen64Plus-Next core. A game uses one of the cartridge's three
 * parts, the controllers' Controller Paks, or nothing. What is added goes to the end: a shorter, older file then
 * still loads, and the rest keeps what saves_new put there. */
static struct {
	uint8_t eeprom[0x800];
	uint8_t pak[SALSA64_MEMPAK_TOTAL];
	uint8_t sram[0x8000];
	uint8_t flash[SALSA64_FLASH_SIZE];
	int64_t clock;  /* seconds the cartridge's clock is ahead of the console's */
} saved;
static struct salsa64_save cart;
static struct salsa64_mempak pak;
static struct salsa64_rtc rtc;
static bool saves_read;
#define CLOCK_MAX (200LL * 366 * 86400)

static uint8_t *cart_part(void)
{
	return cart.type == SALSA64_SAVE_FLASHRAM ? saved.flash : cart.type == SALSA64_SAVE_SRAM_256K ? saved.sram : saved.eeprom;
}

/* A new game: blank saves, until the frontend has put the file's in their place. */
static void saves_new(void)
{
	enum salsa64_save_source from;
	enum salsa64_save_type type = salsa64_save_detect(rom, SALSA64_SAVE_AUTO, &from);
	salsa64_save_init(&cart, type);
	salsa64_mempak_init(&pak);
	memset(&saved, 0xFF, sizeof saved);
	memcpy(saved.pak, pak.data, sizeof saved.pak);
	saved.clock = 0;
	salsa64_rtc_init(&rtc, local_time);
	saves_read = false;
	if (type != SALSA64_SAVE_NONE && cart.type == SALSA64_SAVE_NONE)
		say(RETRO_LOG_WARN, "this game's save type (%s) isn't supported: it can't save", salsa64_save_name(type));
	else
		say(RETRO_LOG_INFO, "saves: %s%sController Pak", cart.type == SALSA64_SAVE_NONE ? "" : salsa64_save_name(cart.type),
		    cart.type == SALSA64_SAVE_NONE ? "" : " and ");
}

static void saves_attach(void)
{
	salsa64_save_attach(&n64.bus, &cart);
	n64.bus.mempak = &pak;
	n64.bus.rtc = &rtc;
}

/* Before the first field: what the frontend read from the file. */
static void saves_from_file(void)
{
	if (saves_read)
		return;
	saves_read = true;
	salsa64_save_load(&cart, cart_part(), cart.size);
	salsa64_mempak_load(&pak, saved.pak, sizeof saved.pak);
	if (saved.clock > -CLOCK_MAX && saved.clock < CLOCK_MAX)  /* a longer file of another core has anything here */
		rtc.offset = saved.clock;
}

/* After each field: only what the game changed. */
static void saves_to_file(void)
{
	if (salsa64_save_dirty(&cart)) {
		memcpy(cart_part(), cart.data, cart.size);
		salsa64_save_flushed(&cart);
	}
	if (salsa64_mempak_dirty(&pak)) {
		memcpy(saved.pak, pak.data, sizeof saved.pak);
		salsa64_mempak_flushed(&pak);
	}
	saved.clock = rtc.offset;
}

/* ---- controllers and what is plugged into them ---- */

#define PORTS        SALSA64_PIF_PORTS
#define QUIET_FIELDS 60  /* without a change to a Controller Pak, before one is pulled out */
#define EMPTY_FIELDS 30  /* between pulling out the old accessory and plugging in the new one */

static const char *const accessory_keys[PORTS] = { "salsa64_pak1", "salsa64_pak2", "salsa64_pak3", "salsa64_pak4" };
static bool plugged[PORTS] = { true, true, true, true };
static uint8_t wanted[PORTS], empty[PORTS];
static uint32_t quiet, pak_writes;
static retro_set_rumble_state_t rumble_cb;
static bool rumbling[PORTS];

static void accessories_read(void)
{
	unsigned i;
	for (i = 0; i < PORTS; i++) {
		struct retro_variable var = { accessory_keys[i], NULL };
		if (!environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var) || !var.value)
			wanted[i] = i ? SALSA64_PIF_ACCESSORY_NONE : SALSA64_PIF_ACCESSORY_CONTROLLER_PAK;
		else
			wanted[i] = !strcmp(var.value, "Controller Pak") ? SALSA64_PIF_ACCESSORY_CONTROLLER_PAK :
			            !strcmp(var.value, "Rumble Pak") ? SALSA64_PIF_ACCESSORY_RUMBLE_PAK : SALSA64_PIF_ACCESSORY_NONE;
	}
}

/* The Controller Pak's data stays in `pak` and in the save file, whatever is plugged in. */
static void accessory_set(unsigned port, uint8_t what)
{
	static const char *const names[] = { "Controller Pak", "nothing", "Rumble Pak" };
	n64.bus.pif.accessory[port] = what;
	n64.bus.pif.rumble[port] = 0;
	n64.bus.pif.pak_err[port] = 0;
	pak.present[port] = what == SALSA64_PIF_ACCESSORY_CONTROLLER_PAK;
	say(RETRO_LOG_INFO, "controller %u: %s", port + 1, names[what]);
}

static void accessories_start(void)
{
	unsigned i;
	accessories_read();
	for (i = 0; i < PORTS; i++) {
		accessory_set(i, wanted[i]);
		empty[i] = 0;
	}
	quiet = 0;
	pak_writes = pak.writes;
}

/* A changed option is a hand that swaps the accessory: not while the game saves, and empty for a moment, so the
 * game sees that it is another one and doesn't take a Rumble Pak for its Controller Pak. */
static void accessories_field(void)
{
	unsigned i;
	quiet = pak.writes == pak_writes ? quiet + 1 : 0;
	pak_writes = pak.writes;
	for (i = 0; i < PORTS; i++) {
		if (empty[i]) {
			if (!--empty[i])
				accessory_set(i, wanted[i]);
		} else if (wanted[i] != n64.bus.pif.accessory[i] && quiet >= QUIET_FIELDS) {
			accessory_set(i, SALSA64_PIF_ACCESSORY_NONE);
			empty[i] = EMPTY_FIELDS;
		}
	}
}

/* The N64's one motor is on or off. Said again twice a second while on: RetroArch stops the motors for its menu. */
static void rumble_field(bool stop)
{
	unsigned i;
	for (i = 0; i < PORTS && rumble_cb; i++) {
		bool on = !stop && plugged[i] && n64.bus.pif.rumble[i];
		if (on == rumbling[i] && !(on && fields % 30 == 0))
			continue;
		rumbling[i] = on;
		rumble_cb(i, RETRO_RUMBLE_STRONG, on ? 0xFFFF : 0);
		rumble_cb(i, RETRO_RUMBLE_WEAK, on ? 0xFFFF : 0);
	}
}

static int8_t stick(int16_t v)
{
	int s = v * 80 / 32767;  /* a real N64 stick reaches about 80 */
	return (int8_t)(s < -80 ? -80 : s > 80 ? 80 : s);
}

static void read_pad(unsigned port)
{
	static const struct { unsigned id; uint16_t button; } map[] = {
		{ RETRO_DEVICE_ID_JOYPAD_B, SALSA64_PAD_A },         { RETRO_DEVICE_ID_JOYPAD_Y, SALSA64_PAD_B },
		{ RETRO_DEVICE_ID_JOYPAD_L2, SALSA64_PAD_Z },        { RETRO_DEVICE_ID_JOYPAD_START, SALSA64_PAD_START },
		{ RETRO_DEVICE_ID_JOYPAD_UP, SALSA64_PAD_D_UP },     { RETRO_DEVICE_ID_JOYPAD_DOWN, SALSA64_PAD_D_DOWN },
		{ RETRO_DEVICE_ID_JOYPAD_LEFT, SALSA64_PAD_D_LEFT }, { RETRO_DEVICE_ID_JOYPAD_RIGHT, SALSA64_PAD_D_RIGHT },
		{ RETRO_DEVICE_ID_JOYPAD_L, SALSA64_PAD_L },         { RETRO_DEVICE_ID_JOYPAD_R, SALSA64_PAD_R },
	};
	struct salsa64_pad pad = { 0 };
	int16_t cx, cy;
	size_t i;

	pad.connected = plugged[port];
	if (pad.connected) {
		for (i = 0; i < sizeof map / sizeof map[0]; i++)
			if (input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, map[i].id))
				pad.buttons |= map[i].button;
		pad.x = stick(input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X));
		pad.y = (int8_t)-stick(input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y));
		cx = input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X);
		cy = input_state_cb(port, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y);
		pad.buttons |= cx < -16000 ? SALSA64_PAD_C_LEFT : cx > 16000 ? SALSA64_PAD_C_RIGHT : 0;
		pad.buttons |= cy < -16000 ? SALSA64_PAD_C_UP : cy > 16000 ? SALSA64_PAD_C_DOWN : 0;
	}
	salsa64_pif_set_pad(&n64.bus, port, &pad);
}

static void read_pads(void)
{
	unsigned i;
	input_poll_cb();
	for (i = 0; i < PORTS; i++)
		read_pad(i);
}

/* ---- the game file: whole in memory, or in pages from the drive ---- */

static struct salsa64_rompg pages;
static FILE *pages_file;
static uint8_t *pages_mem;

/* On the engine's reader thread; nothing else uses the file once the game runs. */
static int pages_read(void *file, uint64_t off, uint8_t *to, size_t bytes)
{
	return game_file_read_at(file, off, to, bytes);
}

static void rom_close(void)
{
	salsa64_rompg_close(&pages);  /* waits for the reader thread */
	if (pages_file)
		fclose(pages_file);
	pages_file = NULL;
	free(pages_mem), free(rom);
	pages_mem = rom = NULL;
}

/* `rom` gets the first 4 KB only, all that the engine wants to have at hand. */
static bool rom_open_pages(FILE *file)
{
	enum salsa64_rom_format format;
	size_t bytes = PAGES_BYTES;
	pages_file = file;
	game_file_unbuffered(file);
	if (!(rom = memalign(128, SALSA64_ROM_IPL3_END)) || fread(rom, 1, SALSA64_ROM_IPL3_END, file) != SALSA64_ROM_IPL3_END)
		return false;
	format = salsa64_rom_normalize(rom, SALSA64_ROM_IPL3_END);
	while (!(pages_mem = memalign(128, bytes)) && bytes > (4u << 20))
		bytes /= 2;
	if (!pages_mem || salsa64_rompg_open(&pages, pages_read, file, rom_bytes, format, SALSA64_ROMPG_PAGE_SHIFT, pages_mem, bytes))
		return false;
	pages.clock_us = now_us;
	say(RETRO_LOG_INFO, "game of %u MB: in pages from the drive, %u MB of them in memory%s", (unsigned)(rom_bytes >> 20),
	    (unsigned)(bytes >> 20), salsa64_rompg_async_start(&pages, PAGES_AHEAD) ? ", without a reader thread" : "");
	return true;
}

static bool rom_open(const char *path)
{
	FILE *file = fopen(path, "rb");
	long size;
	bool ok;
	int why;
	if (!file)
		return false;
	size = game_file_size(file);
	rom_bytes = (uint32_t)size;
	if (size > (long)WHOLE_MAX)
		return rom_open_pages(file);
	ok = size >= (long)SALSA64_ROM_IPL3_END && (rom = memalign(128, (size_t)size)) &&
	     fread(rom, 1, (size_t)size, file) == (size_t)size;
	why = errno;  /* what the log gets is the failed call's, not the close's */
	fclose(file);
	errno = why;
	if (ok)
		salsa64_rom_normalize(rom, rom_bytes);
	return ok;
}

/* ---- libretro ---- */

void retro_set_environment(retro_environment_t cb)
{
	static const struct retro_variable vars[] = {
#ifdef N64_REC
		{ "salsa64_cpu", "Processor (applies on Restart); Recompiler|Interpreter" },
#endif
		{ "salsa64_scale", "Drawing resolution (applies when the game is started again); 640x480|320x240" },
		{ "salsa64_filter", "Picture filter; Smooth|Sharp" },
		{ "salsa64_aspect", "Aspect ratio; 4:3|16:9" },
		{ "salsa64_crop", "Crop the borders; Off|Small|Medium|Large" },
		{ "salsa64_pak1", "Controller 1 accessory (changes within seconds); Controller Pak|Rumble Pak|None" },
		{ "salsa64_pak2", "Controller 2 accessory (changes within seconds); None|Controller Pak|Rumble Pak" },
		{ "salsa64_pak3", "Controller 3 accessory (changes within seconds); None|Controller Pak|Rumble Pak" },
		{ "salsa64_pak4", "Controller 4 accessory (changes within seconds); None|Controller Pak|Rumble Pak" },
		{ NULL, NULL },
	};
	/* Without this list RetroArch never tells the core which ports have a controller. It adds "None" itself. */
	static const struct retro_controller_description pads[] = { { "N64 Controller", RETRO_DEVICE_JOYPAD } };
	static const struct retro_controller_info ports[PORTS + 1] = { { pads, 1 }, { pads, 1 }, { pads, 1 }, { pads, 1 } };
	struct retro_log_callback log;
	environ_cb = cb;
	if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log))
		log_cb = log.log;
	cb(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)vars);
	cb(RETRO_ENVIRONMENT_SET_CONTROLLER_INFO, (void *)ports);
}
void retro_set_video_refresh(retro_video_refresh_t cb) { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { (void)cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { input_poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb) { input_state_cb = cb; }
void retro_set_controller_port_device(unsigned port, unsigned device)
{
	if (port < PORTS)
		plugged[port] = device != RETRO_DEVICE_NONE;
}
unsigned retro_api_version(void) { return RETRO_API_VERSION; }
unsigned retro_get_region(void) { return tv == SALSA64_TV_PAL ? RETRO_REGION_PAL : RETRO_REGION_NTSC; }
void retro_init(void) {}
void retro_deinit(void) {}

void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof *info);
	info->library_name = "Salsa64";
	info->library_version = "0.2.16";
	info->valid_extensions = "z64|n64|v64";
	info->need_fullpath = true;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
	memset(info, 0, sizeof *info);
	options_read(false);
	geometry(&info->geometry);
	info->timing.fps = tv == SALSA64_TV_PAL ? 50.0 : 60000.0 / 1001.0;
	info->timing.sample_rate = AUDIO_RATE;
}

void retro_unload_game(void)
{
	loaded = false;
	rumble_field(true);
#ifdef N64_REC
	rec_stop();
	free(rec);
	rec = NULL;
	code_cache_close();
#endif
#ifdef N64_RSX
	context_destroy();
#endif
	rom_close();
	free(rdram), free(vtx_buf), free(cmd_buf), free(tex_buf), free(cache_buf), free(gfx_st), free(aud_st);
	rdram = vtx_buf = cmd_buf = tex_buf = cache_buf = NULL;
	gfx_st = NULL;
	aud_st = NULL;
}

static bool start(void)
{
	static const struct salsa64_gfx_sink sink = { NULL, gfx_acquire, gfx_done };
	struct salsa64_boot_info info;

#ifdef N64_REC
	rec_stop();
#endif
	rumble_field(true);
	gfx_tasks = fields = audio_n = audio_pos = 0;
	n64_left_out = 0;
	left_out_said = false;
	cycles = 0;
	raster_reset();
	salsa64_n64_init(&n64, rdram, SALSA64_RDRAM_MAX);
	salsa64_cpu_set_idle(&n64.cpu, true);
	n64.bus.rdram_written = rdram_written;
	salsa64_gfx_sync_init(&gfx_sync, gfx_st, &n64.bus, &sink);
	gfx_sync.backend.turbo3d = true;  /* not acclaim: its file is left out (left_out.c) */
	salsa64_rsp_set_gfx(&n64.bus, &gfx_sync.backend);
	salsa64_rsp_set_dpc(&n64.bus, &gfx_sync.dpc);
	salsa64_audio_sync_init(&aud_sync, aud_st, &n64.bus);
	salsa64_rsp_set_audio(&n64.bus, &aud_sync.backend);
	salsa64_ai_set_sink(&n64.bus, audio_push, NULL);
	if (pages_file)
		salsa64_bus_set_rom_paged(&n64.bus, rom, SALSA64_ROM_IPL3_END, rom_bytes, &pages);
	else
		salsa64_bus_set_rom(&n64.bus, rom, rom_bytes);
	saves_attach();
	accessories_start();
	if (!salsa64_boot_hle(&n64, SALSA64_BOOT_TV_AUTO, &info)) {
		say(RETRO_LOG_ERROR, "could not start the game: %s", info.error ? info.error : "?");
		return false;
	}
	tv = info.tv;
	say(RETRO_LOG_INFO, "started: %u bytes, entry %08x, %s Hz", (unsigned)rom_bytes, (unsigned)info.entry, tv == SALSA64_TV_PAL ? "50" : "60");
#ifdef N64_REC
	rec_start();
#endif
	return true;
}

bool retro_load_game(const struct retro_game_info *game)
{
	enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;
	struct retro_rumble_interface rumble = { NULL };
	if (!game || !game->path || !environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt))
		return false;
	rdram  = memalign(65536, SALSA64_RDRAM_MAX);
	gfx_st = memalign(128, sizeof *gfx_st);
	aud_st = memalign(128, sizeof *aud_st);
#ifdef N64_RSX
	{
		static struct retro_hw_render_callback hw;
		memset(&hw, 0, sizeof hw);
		hw.context_type = RETRO_HW_CONTEXT_RSX;
		hw.context_reset = context_reset;
		hw.context_destroy = context_destroy;
		rsx_wanted = environ_cb(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw);
	}
	if (!rdram || !gfx_st || !aud_st || (!rsx_wanted && !software_buffers())) {
#else
	if (!rdram || !gfx_st || !aud_st || !software_buffers()) {
#endif
		say(RETRO_LOG_ERROR, "not enough memory");
		retro_unload_game();
		return false;
	}
	errno = 0;
	if (!rom_open(game->path)) {
		/* The reason tells a file that is not there from a drive or a server that did not answer */
		say(RETRO_LOG_ERROR, "could not read %s (%s)", game->path, errno ? strerror(errno) : "not a game of this system");
		retro_unload_game();
		return false;
	}
	if (environ_cb(RETRO_ENVIRONMENT_GET_RUMBLE_INTERFACE, &rumble))
		rumble_cb = rumble.set_rumble_state;
	saves_new();
	loaded = start();
	if (!loaded)
		retro_unload_game();
	return loaded;
}

void retro_reset(void)
{
	loaded = start();
}

static void log_times(void)
{
	uint64_t now = now_us();
	double n = 60.0 * 1000.0;
	say(RETRO_LOG_INFO, "field %u: %.1f fields/s; ms per field: emulation %.2f, of it display lists %.2f, 3D %.2f; frontend's picture %.2f; pc %08x, "
	    "%u graphics tasks, %u sound tasks, %u unknown", fields, t_line ? 60e6 / (double)(now - t_line) : 0.0,
	    (double)t_emulate / n, (double)t_lists / n, (double)t_draw / n, (double)t_frontend / n, (unsigned)n64.cpu.pc, n64.bus.rsp.stats.gfx,
	    n64.bus.rsp.stats.audio, n64.bus.rsp.stats.unknown_gbi + n64.bus.rsp.stats.unknown_abi);
#ifdef N64_REC
	if (n64.cpu.rec)
		say(RETRO_LOG_INFO, "recompiler: %u KB of code, %llu blocks made, %llu emptied, %llu entries", (unsigned)(salsa64_rec_used(rec) / 256),
		    (unsigned long long)rec->stats.compiled, (unsigned long long)rec->stats.flushes, (unsigned long long)rec->stats.entries);
#endif
	if (n64.bus.rsp.stats.gfx)
		say(RETRO_LOG_INFO, "last display list: %u commands, %u triangles, %u rectangles, %u draws, %u textures (%u reused), "
		    "%u loads", last_list.commands, last_list.triangles, last_list.rects, last_list.draws, last_list.textures,
		    last_list.tex_reused, last_list.loads);
#ifdef N64_RSX
	if (rsx_ready) {
		static struct salsa64_rdp_stats old;
		struct salsa64_rdp_stats st;
		salsa64_rdp_get_stats(&st);
		say(RETRO_LOG_INFO, "3D: ms per field: translate %.2f, wait for a copy to memory %.2f, wait for buffers %.2f; "
		    "per field: %.1f copies, %.1f waited for", (double)(st.us_translate - old.us_translate) / n,
		    (double)(st.us_readback_wait - old.us_readback_wait) / n, (double)(st.us_set_wait - old.us_set_wait) / n,
		    (st.readbacks - old.readbacks) / 60.0, (st.readback_waits - old.readback_waits) / 60.0);
		old = st;
	}
#endif
	if (pages_file) {
		struct salsa64_rompg_win w;
		static uint64_t errors;
		salsa64_rompg_window(&pages, &w);
		if (w.miss || w.wait_n || w.ra)
			say(RETRO_LOG_INFO, "game pages: %u waited for (%.1f ms), %u read ahead (%u in time, %u late: %.1f ms); slowest read %.1f ms",
			    (unsigned)w.miss, w.cold_us / 1000.0, (unsigned)w.ra, (unsigned)w.pf_hit, (unsigned)w.wait_n, w.wait_us / 1000.0,
			    pages.read_max_us / 1000.0);
		if (pages.errs > errors)
			say(RETRO_LOG_ERROR, "the drive failed to give %u pages of the game", (unsigned)(pages.errs - errors));
		errors = pages.errs;
	}
	if (fields == 60)
		say(RETRO_LOG_INFO, "memory left: %u KB", free_kb());
	if (n64_left_out && !left_out_said) {
		left_out_said = true;
		say(RETRO_LOG_WARN, "this game draws with a part of Salsa64 that this core leaves out for its licence: no picture");
	}
	t_line = now;
	t_emulate = t_lists = t_draw = t_frontend = 0;
}

void retro_run(void)
{
	uint64_t t;
	if (!loaded)
		return;
	{
		bool changed = false;
		if (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &changed) && changed) {
			options_read(true);
			accessories_read();
		}
	}
	saves_from_file();
	accessories_field();
	read_pads();
	t = now_us();
	cycles += salsa64_n64_run_field(&n64);
	t_emulate += now_us() - t;
	rumble_field(false);
	saves_to_file();
	show();
	if (audio_n) {
		audio_batch_cb(audio, audio_n);
		audio_n = 0;
	}
	if (++fields % 60 == 0)
		log_times();
}

size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *data, size_t size) { (void)data; (void)size; return false; }
bool retro_unserialize(const void *data, size_t size) { (void)data; (void)size; return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) { (void)index; (void)enabled; (void)code; }
void *retro_get_memory_data(unsigned id)
{
	return id == RETRO_MEMORY_SAVE_RAM ? (void *)&saved : id == RETRO_MEMORY_SYSTEM_RAM ? rdram : NULL;
}
size_t retro_get_memory_size(unsigned id)
{
	return !rdram ? 0 : id == RETRO_MEMORY_SAVE_RAM ? sizeof saved : id == RETRO_MEMORY_SYSTEM_RAM ? SALSA64_RDRAM_MAX : 0;
}
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num)
{
	(void)type; (void)info; (void)num;
	return false;
}
