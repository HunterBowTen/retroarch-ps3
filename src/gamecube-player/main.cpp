// SPDX-License-Identifier: GPL-2.0-only
// A small PSL1GHT host for HarissaCube. The only launch argument is a disc path.
#include <audio/audio.h>
#include <io/pad.h>
#include <malloc.h>
#include <np/np.h>
#include <rsx/rsx.h>
#include <sys/process.h>
#include <sys/stat.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <libretro_rsx.h>
#include "audio_queue.h"

SYS_PROCESS_PARAM(1001, 0x100000)

#define APP "/dev_hdd0/game/RRSX00001/USRDIR"
static bool quit, return_menu;
static padData pad;
static retro_hw_render_interface_rsx iface;
static retro_hw_render_callback hw;
static retro_rsx_image frame;
static gcmContextData *ctx;
static u32 buffers[2], upload, width, height, view;
static void *pixels;
static unsigned next_buffer;
static bool pending;

static void system_event(u64 event, u64, void *)
{
    if (event == SYSUTIL_EXIT_GAME)
        quit = true;
}

static void poll()
{
    padData data = {};
    if (ioPadGetData(0, &data) != 0)
        memset(&pad, 0, sizeof pad);
    else if (data.len)
        pad = data;
    if (pad.BTN_L3 && pad.BTN_R3)
        return_menu = true;
}

static int16_t input(unsigned port, unsigned device, unsigned stick, unsigned id)
{
    if (port || !pad.len)
        return 0;
    if (device == RETRO_DEVICE_ANALOG)
    {
        int value = stick ? (id ? pad.ANA_R_V : pad.ANA_R_H) : (id ? pad.ANA_L_V : pad.ANA_L_H);
        return (value - 128) * 256;
    }
    switch (id)
    {
        case RETRO_DEVICE_ID_JOYPAD_B: return pad.BTN_CROSS;
        case RETRO_DEVICE_ID_JOYPAD_A: return pad.BTN_CIRCLE;
        case RETRO_DEVICE_ID_JOYPAD_X: return pad.BTN_TRIANGLE;
        case RETRO_DEVICE_ID_JOYPAD_Y: return pad.BTN_SQUARE;
        case RETRO_DEVICE_ID_JOYPAD_START: return pad.BTN_START;
        case RETRO_DEVICE_ID_JOYPAD_UP: return pad.BTN_UP;
        case RETRO_DEVICE_ID_JOYPAD_DOWN: return pad.BTN_DOWN;
        case RETRO_DEVICE_ID_JOYPAD_RIGHT: return pad.BTN_RIGHT;
        case RETRO_DEVICE_ID_JOYPAD_LEFT: return pad.BTN_LEFT;
        case RETRO_DEVICE_ID_JOYPAD_R: return pad.BTN_R1;
        case RETRO_DEVICE_ID_JOYPAD_L2: return pad.BTN_L2;
        case RETRO_DEVICE_ID_JOYPAD_R2: return pad.BTN_R2;
        default: return 0;
    }
}

static bool publish(void *, const retro_rsx_image *image)
{
    frame = image ? *image : retro_rsx_image{};
    return true;
}

static bool display()
{
    videoState state;
    videoResolution res;
    videoConfiguration config = {};
    iface.io_size = 16u << 20;
    iface.io_used = 1u << 20;
    iface.io_address = memalign(1u << 20, iface.io_size);
    if (!iface.io_address || rsxInit(&ctx, iface.io_used, iface.io_size, iface.io_address)
        || videoGetState(0, 0, &state) || videoGetResolution(state.displayMode.resolution, &res))
        return false;
    iface.io_used += 65536; // GCM control area after the command buffer
    iface.context = ctx;
    iface.interface_version = RETRO_HW_RENDER_INTERFACE_RSX_VERSION;
    iface.interface_type = RETRO_HW_RENDER_INTERFACE_RSX;
    iface.set_image = publish;
    width = res.width;
    height = res.height;
    view = state.displayMode.aspect == VIDEO_ASPECT_16_9 ? width * 3 / 4 : width;
    config.resolution = state.displayMode.resolution;
    config.aspect = state.displayMode.aspect;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.pitch = width * 4;
    if (videoConfigure(0, &config, NULL, 0))
        return false;
    for (unsigned i = 0; i < 2; ++i)
    {
        void *p = rsxMemalign(64, config.pitch * height);
        if (!p || rsxAddressToOffset(p, &buffers[i])
            || gcmSetDisplayBuffer(i, buffers[i], config.pitch, width, height))
            return false;
        memset(p, 0, config.pitch * height);
    }
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    gcmResetFlipStatus();
    pixels = rsxMemalign(64, 720 * 576 * 4);
    return pixels && !rsxAddressToOffset(pixels, &upload);
}

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (pending)
    {
        for (int i = 0; i < 5000 && gcmGetFlipStatus(); ++i)
            usleep(200);
        if (gcmGetFlipStatus())
        {
            quit = true;
            return;
        }
        gcmResetFlipStatus();
    }
    if (data && data != RETRO_HW_FRAME_BUFFER_VALID && w <= 720 && h <= 576)
    {
        for (unsigned y = 0; y < h; ++y)
            memcpy((u8 *)pixels + y * 720 * 4, (const u8 *)data + y * pitch, w * 4);
        frame = {upload, 720 * 4, w, h};
    }
    if (frame.width && frame.height)
    {
        gcmTransferScale s = {};
        gcmTransferSurface dst = {};
        s.conversion = GCM_TRANSFER_CONVERSION_TRUNCATE;
        s.format = GCM_TRANSFER_SCALE_FORMAT_A8R8G8B8;
        s.origin = GCM_TRANSFER_ORIGIN_CORNER;
        s.operation = GCM_TRANSFER_OPERATION_SRCCOPY;
        s.interp = GCM_TRANSFER_INTERPOLATOR_NEAREST;
        s.clipW = width;
        s.clipH = s.outH = height;
        s.outW = view;
        s.outX = (width - view) / 2;
        s.inW = frame.width;
        s.inH = frame.height;
        s.ratioX = rsxGetFixedSint32(float(frame.width) / view);
        s.ratioY = rsxGetFixedSint32(float(frame.height) / height);
        s.pitch = frame.pitch;
        s.offset = frame.offset;
        dst.format = GCM_TRANSFER_SURFACE_FORMAT_A8R8G8B8;
        dst.pitch = width * 4;
        dst.offset = buffers[next_buffer];
        rsxSetTransferScaleMode(ctx, GCM_TRANSFER_LOCAL_TO_LOCAL, GCM_TRANSFER_SURFACE);
        rsxSetTransferScaleSurface(ctx, &s, &dst);
    }
    if (gcmSetFlip(ctx, next_buffer))
        quit = true;
    rsxFlushBuffer(ctx);
    gcmSetWaitFlip(ctx);
    pending = true;
    next_buffer ^= 1;
}

static audioPortConfig audio;
static u32 port;
static bool playing;
static size_t samples(const int16_t *data, size_t count)
{
    static AudioQueue queue;
    if (playing)
        queue.push(data, count, (volatile u64 *)(uintptr_t)audio.readIndex,
                   (float *)(uintptr_t)audio.audioDataStart);
    return count;
}

static FILE *diagnostics;
static void log_line(retro_log_level level, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    if (diagnostics)
    {
        vfprintf(diagnostics, fmt, args);
        fflush(diagnostics);
    }
    else if (level >= RETRO_LOG_WARN)
        vprintf(fmt, args);
    va_end(args);
}

static bool environment(unsigned command, void *out)
{
    switch (command)
    {
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
            ((retro_log_callback *)out)->log = log_line;
            return true;
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
            return *(retro_pixel_format *)out == RETRO_PIXEL_FORMAT_XRGB8888;
        case RETRO_ENVIRONMENT_SET_HW_RENDER:
            hw = *(retro_hw_render_callback *)out;
            return hw.context_type == RETRO_HW_CONTEXT_RSX;
        case RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE:
            *(const retro_hw_render_interface_rsx **)out = &iface;
            return true;
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
            *(const char **)out = APP "/gamecube";
            return true;
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
            *(const char **)out = APP "/gamecube/saves";
            return true;
        case RETRO_ENVIRONMENT_GET_VARIABLE:
        {
            retro_variable *v = (retro_variable *)out;
            if (strcmp(v->key, "harissacube_cpu"))
                return false;
            v->value = access(APP "/gamecube/interpreter", F_OK) ? "Recompiler" : "Interpreter";
            return true;
        }
        default: return false;
    }
}

int main(int argc, char **argv)
{
    if (!access(APP "/gamecube/interpreter", F_OK))
        diagnostics = fopen(APP "/gamecube/player.log", "w");
    const char *disc = nullptr;
    for (int i = 1; i < argc; ++i)
        if (argv[i] && argv[i][0] == '/')
        {
            disc = argv[i];
            break;
        }
    log_line(RETRO_LOG_INFO, "argc=%d disc=%s\n", argc, disc ? disc : "(none)");
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, system_event, NULL);
    if (disc && display())
    {
        log_line(RETRO_LOG_INFO, "display ready\n");
        mkdir(APP "/gamecube/saves", 0777);
        ioPadInit(1);
        retro_set_environment(environment);
        retro_set_video_refresh(video);
        retro_set_audio_sample_batch(samples);
        retro_set_input_poll(poll);
        retro_set_input_state(input);
        retro_init();
        retro_game_info game = {};
        game.path = disc;
        if (retro_load_game(&game))
        {
            if (hw.context_reset)
                hw.context_reset();
            audioPortParam params = {2, 16, 0, 1.0f};
            bool ready = !audioInit();
            bool opened = ready && !audioPortOpen(&params, &port);
            playing = opened && !audioGetPortConfig(port, &audio) && !audioPortStart(port);
            while (!quit && !return_menu)
            {
                sysUtilCheckCallback();
                retro_run();
            }
            if (playing) audioPortStop(port);
            if (opened) audioPortClose(port);
            if (ready) audioQuit();
            rsxFinish(ctx, 1);
            retro_unload_game();
        }
        retro_deinit();
        ioPadEnd();
    }
    if (diagnostics) fclose(diagnostics);
    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
    if (!quit)
    {
        sysModuleLoad(SYSMODULE_SYSUTIL_NP);
        void *pool = malloc(SYS_NP_MIN_POOL_SIZE);
        if (pool && !sysNpInit(SYS_NP_MIN_POOL_SIZE, pool))
            sysNpDrmProcessExitSpawn(NULL, APP "/EBOOT.BIN", NULL, NULL, NULL, 0,
                1001, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
    }
    return 0;
}
