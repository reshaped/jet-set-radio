#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

static struct sd_host_cmd midi_set_pitch_cmd;

SDE_ERR sdDrvMidiSetPitch(SDMIDI handle, Sint32 pitch)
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
    lev = (Sint16)pitch + SD_PITCH_BIAS;
    midi_set_pitch_cmd.cmd = SD_HOST_CMD_MIDI_PITCH;
    SD_HOST_CMD_PRM(midi_set_pitch_cmd, 0) =
        ((struct sd_port_head *)handle)->port;
    SD_HOST_CMD_PRM(midi_set_pitch_cmd, 2) = lev;
    SD_HOST_CMD_PRM(midi_set_pitch_cmd, 3) = lev >> 8;
    result = sdHostCmdSet(&midi_set_pitch_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvMidiSetPitch, result);
    }
    return result;
}
