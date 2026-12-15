#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMidiGetFxLev(SDMIDI handle, Sint8 *fx_lev)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 address;
    Sint8 value;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (fx_lev == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    address = (Sint32)&SD_SND_MIDI_STATUS(handle)->fx_lev;
    sdSndMemReadSint8(address, &value);
    *fx_lev = value - SD_LEVEL_BIAS;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMidiGetFxLev, result);
    }
    return result;
}
