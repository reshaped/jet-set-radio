#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd pstm_set_pan_cmd;

SDE_ERR sdDrvPstmSetPan(SDPSTM handle, Sint8 ch, Sint8 pan)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 port;
    Sint32 i;
    Sint32 lev;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    port = ((struct sd_port_head *)handle)->port;
    ext = &sdgWrkPtr->pstm_ext[port];
    lev = pan + SD_LEVEL_BIAS;
    for (i = 0; i < ext->slot_num; i++) {
        if (ch == i || ch == SDD_PSTM_PORT_SLOT_ALL) {
            SD_HOST_CMD_NO(pstm_set_pan_cmd) = SD_HOST_CMD_PSTM_PAN;
            SD_HOST_CMD_PRM(pstm_set_pan_cmd, 0) = ext->slot_no[i];
            SD_HOST_CMD_PRM(pstm_set_pan_cmd, 1) = lev;
            result = sdHostCmdSet(&pstm_set_pan_cmd);
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        /* @bug sdDrvPstmSetPan reports a failure to sdSysErrTrap as
         * sdPstmSetPan's. sdPstmServer calls it as a fade advances, so a
         * failure there is reported as an sdPstmSetPan no caller made */
        sdSysErrTrap((void *)sdPstmSetPan, result);
    }
    return result;
}
