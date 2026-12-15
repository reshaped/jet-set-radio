#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdDrvFinish(void)
{
    static struct sd_host_cmd drv_finish_cmd;
    SDE_ERR result;
    Sint32 mask;
    Sint32 num;
    Uint32 stat;
    Uint8 waits;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    do {
        sdMemBlkQueueGetPushNum(&num);
        sdSysServer();
    } while (num > 0);
    result = sdDrvCheckExecute();
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdSndStopAll();
    sdSndClearFxPrg();
    /* @bug sdSysFlushHostCmd returns SDE_ERR_NOTHING in every case, so the
     * loop never repeats. the sdSysServer calls in the waits below send
     * what stays queued */
    do {
        result = sdSysFlushHostCmd();
        sdSysServer();
    } while (result != SDE_ERR_NOTHING);
    do {
        sdSndMemReadUint8(sdgWrkPtr->stat_adr, &waits);
        sdSysServer();
    } while (waits != 0);
    while (sdgWrkPtr->blocks.in_transfer != NULL) {
        sdSysServer();
    }
    drv_finish_cmd.cmd = SD_HOST_CMD_DRV_FINISH;
    drv_finish_cmd.prm[2] = 'S';
    drv_finish_cmd.prm[3] = 'E';
    drv_finish_cmd.prm[4] = 'G';
    drv_finish_cmd.prm[5] = 'A';
    result = sdHostCmdSet(&drv_finish_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    /* @bug this loop never repeats either */
    do {
        result = sdSysFlushHostCmd();
        sdSysServer();
    } while (result != SDE_ERR_NOTHING);
    while (sdgWrkPtr->blocks.in_transfer != NULL) {
        sdSysServer();
    }
    do {
        sdSndMemReadUint8(sdgWrkPtr->stat_adr, &waits);
        sdSysServer();
    } while (waits != 0);
    do {
        sdSndMemReadUint32(SD_DRV_INFO_ADR(sdgWrkPtr->drv_info_adr, stat),
                           &stat);
        sdSysServer();
    } while (stat != SD_DRV_STAT_FINISHED);
    sdgExistSndDrv = FALSE;
exit:
    set_imask(mask);
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvFinish, result);
    }
    return result;
}
