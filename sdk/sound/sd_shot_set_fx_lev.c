#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd shot_set_fx_lev_cmd;

SDE_ERR sdShotSetFxLev(SDSHOT handle, const Sint8 fx_lev)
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
    lev = fx_lev + SD_LEVEL_BIAS;
    shot_set_fx_lev_cmd.cmd = SD_HOST_CMD_SHOT_SET_FX_LEV;
    SD_HOST_CMD_PRM(shot_set_fx_lev_cmd, 0) =
        ((struct sd_port_head *)handle)->port;
    SD_HOST_CMD_PRM(shot_set_fx_lev_cmd, 1) = lev;
    result = sdHostCmdSet(&shot_set_fx_lev_cmd);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotSetFxLev, result);
    }
    return result;
}
