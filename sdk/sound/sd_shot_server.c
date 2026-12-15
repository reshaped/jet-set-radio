#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdShotServer(void)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_port *port;
    Sint32 prev;
    Sint32 i;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
    } else {
        for (i = 0; i < SD_SHOT_PORT_NUM; i++) {
            if (sdgWrkPtr->modules->by_kind.shot[i].opened != TRUE) {
                continue;
            }
            port = &sdgWrkPtr->modules->by_kind.shot[i];
            if (port->step.vol != 0) {
                prev = port->cur.vol;
                port->cur.vol += port->step.vol;
                if (port->step.vol < 0) {
                    if (port->cur.vol <= port->target.vol) {
                        port->step.vol = 0;
                        port->cur.vol = port->target.vol;
                    }
                }
                if (port->step.vol > 0) {
                    if (port->target.vol <= port->cur.vol) {
                        port->step.vol = 0;
                        port->cur.vol = port->target.vol;
                    }
                }
                if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                    (port->cur.vol & ~(SD_LEVEL_UNIT - 1))) {
                    sdDrvShotSetVol((SDSHOT)port,
                                    port->cur.vol / SD_LEVEL_UNIT);
                }
            }
            if (port->step.pan != 0) {
                prev = port->cur.pan;
                port->cur.pan += port->step.pan;
                if (port->step.pan < 0) {
                    if (port->cur.pan <= port->target.pan) {
                        port->step.pan = 0;
                        port->cur.pan = port->target.pan;
                    }
                }
                if (port->step.pan > 0) {
                    if (port->target.pan <= port->cur.pan) {
                        port->step.pan = 0;
                        port->cur.pan = port->target.pan;
                    }
                }
                if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                    (port->cur.pan & ~(SD_LEVEL_UNIT - 1))) {
                    sdDrvShotSetPan((SDSHOT)port,
                                    port->cur.pan / SD_LEVEL_UNIT);
                }
            }
            if (port->step.pitch != 0) {
                prev = port->cur.pitch;
                port->cur.pitch += port->step.pitch;
                if (port->step.pitch < 0) {
                    if (port->cur.pitch <= port->target.pitch) {
                        port->step.pitch = 0;
                        port->cur.pitch = port->target.pitch;
                    }
                }
                if (port->step.pitch > 0) {
                    if (port->target.pitch <= port->cur.pitch) {
                        port->step.pitch = 0;
                        port->cur.pitch = port->target.pitch;
                    }
                }
                if ((prev & ~(SD_LEVEL_UNIT - 1)) !=
                    (port->cur.pitch & ~(SD_LEVEL_UNIT - 1))) {
                    sdDrvShotSetPitch((SDSHOT)port,
                                      port->cur.pitch / SD_LEVEL_UNIT);
                }
            }
        }
    }
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotServer, result);
    }
    return result;
}
