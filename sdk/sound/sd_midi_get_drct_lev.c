#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMidiGetDrctLev(SDMIDI handle, Sint8 *drct_lev)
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
    if (drct_lev == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    address = (Sint32)&SD_SND_MIDI_STATUS(handle)->drct_lev;
    sdSndMemReadSint8(address, &value);
    *drct_lev = value - SD_LEVEL_BIAS;
exit:
    if (result != SDE_ERR_NOTHING) {
        /* @bug sdMidiGetDrctLev reports a failure to sdSysErrTrap as
         * sdMidiGetStat's, not its own */
        sdSysErrTrap((void *)sdMidiGetStat, result);
    }
    return result;
}
