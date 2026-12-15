#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd midi_set_pan_cmd;

SDE_ERR sdDrvMidiSetPan(SDMIDI handle, Sint32 pan)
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
    lev = (Sint8)pan + SD_LEVEL_BIAS;
    midi_set_pan_cmd.cmd = SD_HOST_CMD_MIDI_PAN;
    SD_HOST_CMD_PRM(midi_set_pan_cmd, 0) =
        ((struct sd_port_head *)handle)->port;
    SD_HOST_CMD_PRM(midi_set_pan_cmd, 1) = lev;
    result = sdHostCmdSet(&midi_set_pan_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvMidiSetPan, result);
    }
    return result;
}
