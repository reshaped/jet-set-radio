#include <sd_work.h>
#include <sg_sd.h>

static struct sd_host_cmd shot_stop_cmd;

SDE_ERR sdShotStop(SDSHOT handle)
{
    struct sd_port *port = (struct sd_port *)handle;
    SDE_ERR result;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    shot_stop_cmd.cmd = SD_HOST_CMD_SHOT_STOP;
    SD_HOST_CMD_PRM(shot_stop_cmd, 0) = ((struct sd_port_head *)handle)->port;
    SD_HOST_CMD_PRM(shot_stop_cmd, 1) = port->unk_68 == 0 ? 0 : 1;
    result = sdHostCmdSet(&shot_stop_cmd);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotStop, result);
    }
    return result;
}
