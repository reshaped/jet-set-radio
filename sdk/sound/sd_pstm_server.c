#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmServer(void)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_port *port;
    struct sd_pstm_port_ext *ext;
    Sint32 prev;
    Sint32 i;
    Sint32 ch;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
    } else {
        for (i = 0; i < SD_PSTM_PORT_NUM; i++) {
            if (sdgWrkPtr->modules->by_kind.pstm[i].opened == TRUE) {
                port = &sdgWrkPtr->modules->by_kind.pstm[i];
                ext = &sdgWrkPtr->pstm_ext[i];
                result = sdPstmOnMemServer((SDPSTM)port);
                if (result != SDE_ERR_NOTHING) {
                    break;
                }
                for (ch = 0; ch < ext->slot_max; ch++) {
                    if (ext->step[ch].vol != 0) {
                        prev = ext->cur[ch].vol;
                        ext->cur[ch].vol += ext->step[ch].vol;
                        if (ext->step[ch].vol < 0 &&
                            ext->cur[ch].vol <= ext->target[ch].vol) {
                            ext->step[ch].vol = 0;
                            ext->cur[ch].vol = ext->target[ch].vol;
                        }
                        if (ext->step[ch].vol > 0 &&
                            ext->target[ch].vol <= ext->cur[ch].vol) {
                            ext->step[ch].vol = 0;
                            ext->cur[ch].vol = ext->target[ch].vol;
                        }
                        if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                            (ext->cur[ch].vol & ~(SD_LEVEL_UNIT - 1))) {
                            sdDrvPstmSetVol((SDPSTM)port, ch,
                                            ext->cur[ch].vol / SD_LEVEL_UNIT);
                        }
                    }
                    if (ext->step[ch].pan != 0) {
                        prev = ext->cur[ch].pan;
                        ext->cur[ch].pan += ext->step[ch].pan;
                        if (ext->step[ch].pan < 0 &&
                            ext->cur[ch].pan <= ext->target[ch].pan) {
                            ext->step[ch].pan = 0;
                            ext->cur[ch].pan = ext->target[ch].pan;
                        }
                        if (ext->step[ch].pan > 0 &&
                            ext->target[ch].pan <= ext->cur[ch].pan) {
                            ext->step[ch].pan = 0;
                            ext->cur[ch].pan = ext->target[ch].pan;
                        }
                        if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                            (ext->cur[ch].pan & ~(SD_LEVEL_UNIT - 1))) {
                            sdDrvPstmSetPan((SDPSTM)port, ch,
                                            ext->cur[ch].pan / SD_LEVEL_UNIT);
                        }
                    }
                    if (ext->step[ch].pitch != 0) {
                        prev = ext->cur[ch].pitch;
                        ext->cur[ch].pitch += ext->step[ch].pitch;
                        if (ext->step[ch].pitch < 0 &&
                            ext->cur[ch].pitch <= ext->target[ch].pitch) {
                            ext->step[ch].pitch = 0;
                            ext->cur[ch].pitch = ext->target[ch].pitch;
                        }
                        if (ext->step[ch].pitch > 0 &&
                            ext->target[ch].pitch <= ext->cur[ch].pitch) {
                            ext->step[ch].pitch = 0;
                            ext->cur[ch].pitch = ext->target[ch].pitch;
                        }
                        if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                            (ext->cur[ch].pitch & ~(SD_LEVEL_UNIT - 1))) {
                            sdDrvPstmSetPitch((SDPSTM)port, ch,
                                              ext->cur[ch].pitch /
                                                  SD_LEVEL_UNIT);
                        }
                    }
                }
            }
        }
    }
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmServer, result);
    }
    return result;
}
