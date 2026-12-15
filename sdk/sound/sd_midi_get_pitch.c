#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMidiGetPitch(SDMIDI handle, Sint16 *pitch)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 address;
    Sint32 value;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (pitch == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    address = (Sint32)&SD_SND_MIDI_STATUS(handle)->pitch;
    sdSndMemReadSint32(address, &value);
    *pitch = value + SD_PITCH_BIAS;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMidiGetPitch, result);
    }
    /* @bug sdMidiGetPitch returns SDE_ERR_NOTHING even where it has reported
     * a failure to sdSysErrTrap */
    return SDE_ERR_NOTHING;
}
