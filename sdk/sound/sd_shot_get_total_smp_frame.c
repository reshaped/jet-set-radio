#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdShotGetTotalSmpFrame(SDSHOT handle, Uint32 *cur_smp_frame)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 address;
    Uint32 value;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    address = (Sint32)&SD_SND_SHOT_STATUS(handle)->total_smp_frame;
    sdSndMemReadUint32(address, &value);
    *cur_smp_frame = value;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotGetTotalSmpFrame, result);
    }
    return result;
}
