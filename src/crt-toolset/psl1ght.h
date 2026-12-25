/* Bridge the PS3DK presentation calls to the PSL1GHT used by RetroRSX. */
#include <lv2/process.h>
#include <rsx/rsx.h>
#include <sysutil/sysutil.h>

/* Native values returned by videoGetState (Toolset APP_REVIEW_2026-11-11). */
#define CELL_VIDEO_OUT_OUTPUT_STATE_ENABLED 0
#define CELL_VIDEO_OUT_OUTPUT_STATE_PREPARING 2
#define CELL_SYSUTIL_REQUEST_EXITGAME SYSUTIL_EXIT_GAME
#define CELL_SYSUTIL_DRAWING_BEGIN SYSUTIL_DRAW_BEGIN
#define CELL_SYSUTIL_DRAWING_END SYSUTIL_DRAW_END
#define CELL_SYSUTIL_SYSTEM_MENU_OPEN SYSUTIL_MENU_OPEN
#define CELL_SYSUTIL_SYSTEM_MENU_CLOSE SYSUTIL_MENU_CLOSE
#define cellSysutilCheckCallback sysUtilCheckCallback
#define cellSysutilRegisterCallback sysUtilRegisterCallback
#define cellSysutilUnregisterCallback sysUtilUnregisterCallback

static gcmContextData *crt_context;
#define CELL_GCM_CURRENT crt_context
#define CellGcmContextData gcmContextData
#define cellGcmInit(cmd, size, mem) rsxInit(&crt_context, cmd, size, mem)
#define cellGcmAddressToOffset rsxAddressToOffset
#define cellGcmFlush rsxFlushBuffer
#define cellGcmGetFlipStatus gcmGetFlipStatus
#define cellGcmGetLabelAddress gcmGetLabelAddress
#define cellGcmResetFlipStatus gcmResetFlipStatus
#define cellGcmSetDisplayBuffer gcmSetDisplayBuffer
#define cellGcmSetFlip gcmSetFlip
#define cellGcmSetFlipMode gcmSetFlipMode
#define cellGcmSetWaitFlip gcmSetWaitFlip
#define cellGcmSetWriteBackEndLabel rsxSetWriteBackendLabel

#include <ppu-asm.h>
#include <sys/systime.h>
#define socketclose netClose
static uint64_t sys_time_get_system_time(void)
{
   uint64_t ticks = __gettime();
   uint64_t hz = sysGetTimebaseFrequency();
   return (ticks / hz) * 1000000 + (ticks % hz) * 1000000 / hz;
}

#include <np/np.h>
#include <sysmodule/sysmodule.h>

/* Salamander is an NPDRM EBOOT, unlike the standalone tool SELF. */
static void return_to_retrorsx(void)
{
   void *pool = malloc(SYS_NP_MIN_POOL_SIZE);
   sysModuleLoad(SYSMODULE_SYSUTIL_NP);
   if (pool && !sysNpInit(SYS_NP_MIN_POOL_SIZE, pool))
      sysNpDrmProcessExitSpawn(NULL, "/dev_hdd0/game/" RETRORSX_ID "/USRDIR/EBOOT.BIN",
            NULL, NULL, NULL, 0, 1001, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
}
