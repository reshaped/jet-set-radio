#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd pstm_set_pitch_cmd;

SDE_ERR sdDrvPstmSetPitch(SDPSTM handle, Sint8 ch, Sint16 pitch)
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
    lev = pitch + SD_PITCH_BIAS;
    for (i = 0; i < ext->slot_num; i++) {
        if (ch == i || ch == SDD_PSTM_PORT_SLOT_ALL) {
            SD_HOST_CMD_NO(pstm_set_pitch_cmd) = SD_HOST_CMD_PSTM_PITCH;
            SD_HOST_CMD_PRM(pstm_set_pitch_cmd, 0) = ext->slot_no[i];
            SD_HOST_CMD_PRM(pstm_set_pitch_cmd, 2) = lev;
            SD_HOST_CMD_PRM(pstm_set_pitch_cmd, 3) = lev >> 8;
            result = sdHostCmdSet(&pstm_set_pitch_cmd);
            if (result != SDE_ERR_NOTHING) {
                break;
            }
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        /* @bug sdDrvPstmSetPitch reports a failure to sdSysErrTrap as
         * sdPstmSetPitch's. sdPstmServer calls it as a fade advances, so a
         * failure there is reported as an sdPstmSetPitch no caller made */
        sdSysErrTrap((void *)sdPstmSetPitch, result);
    }
    return result;
}
