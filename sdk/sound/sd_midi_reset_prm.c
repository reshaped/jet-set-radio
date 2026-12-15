#include <sd_work.h>
#include <sg_sd.h>

static struct sd_host_cmd midi_reset_cmd;

SDE_ERR sdMidiResetPrm(SDMIDI handle)
{
    SDE_ERR result;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    midi_reset_cmd.cmd = SD_HOST_CMD_MIDI_RESET_PRM;
    SD_HOST_CMD_PRM(midi_reset_cmd, 0) = ((struct sd_port_head *)handle)->port;
    result = sdHostCmdSet(&midi_reset_cmd);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdMidiResetPrmWrk((struct sd_port *)handle);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMidiResetPrm, result);
    }
    return result;
}
