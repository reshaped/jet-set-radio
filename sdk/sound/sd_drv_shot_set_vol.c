#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd shot_set_vol_cmd;

SDE_ERR sdDrvShotSetVol(SDSHOT handle, Sint8 vol)
{
    SDE_ERR result;
    Sint32 lev;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    lev = vol + SD_LEVEL_BIAS;
    shot_set_vol_cmd.cmd = SD_HOST_CMD_SHOT_VOL;
    SD_HOST_CMD_PRM(shot_set_vol_cmd, 0) =
        ((struct sd_port_head *)handle)->port;
    SD_HOST_CMD_PRM(shot_set_vol_cmd, 1) = lev;
    result = sdHostCmdSet(&shot_set_vol_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvShotSetVol, result);
    }
    return result;
}
