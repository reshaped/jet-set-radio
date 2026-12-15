#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd pstm_set_vol_cmd;

SDE_ERR sdDrvPstmSetVol(SDPSTM handle, Sint8 ch, Sint8 vol)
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
    lev = vol + SD_LEVEL_BIAS;
    for (i = 0; i < ext->slot_num; i++) {
        if (ch == i || ch == SDD_PSTM_PORT_SLOT_ALL) {
            SD_HOST_CMD_NO(pstm_set_vol_cmd) = SD_HOST_CMD_PSTM_VOL;
            SD_HOST_CMD_PRM(pstm_set_vol_cmd, 0) = ext->slot_no[i];
            SD_HOST_CMD_PRM(pstm_set_vol_cmd, 1) = lev;
            result = sdHostCmdSet(&pstm_set_vol_cmd);
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        /* @bug sdDrvPstmSetVol reports a failure to sdSysErrTrap as
         * sdPstmSetVol's. sdPstmServer calls it as a fade advances, so a
         * failure there is reported as an sdPstmSetVol no caller made */
        sdSysErrTrap((void *)sdPstmSetVol, result);
    }
    return result;
}
