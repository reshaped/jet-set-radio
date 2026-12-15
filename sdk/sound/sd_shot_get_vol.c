#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdShotGetVol(SDSHOT handle, Sint8 *vol)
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
    /* @bug vol goes untested for null, where sdMidiGetVol tests it */
    address = (Sint32)&SD_SND_SHOT_STATUS(handle)->vol;
    sdSndMemReadSint8(address, &value);
    *vol = value - SD_LEVEL_BIAS;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotGetVol, result);
    }
    return result;
}
