#include <sd_work.h>
#include <sg_sd.h>

static struct sd_host_cmd shot_reset_cmd;

SDE_ERR sdShotResetPrm(SDSHOT handle)
{
    SDE_ERR result;

    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    shot_reset_cmd.cmd = SD_HOST_CMD_SHOT_RESET_PRM;
    SD_HOST_CMD_PRM(shot_reset_cmd, 0) = ((struct sd_port_head *)handle)->port;
    result = sdHostCmdSet(&shot_reset_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdShotResetPrmWrk((struct sd_port *)handle);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotResetPrm, result);
    }
    return result;
}
