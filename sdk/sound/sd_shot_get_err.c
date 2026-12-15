#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdShotGetErr(SDSHOT handle, Uint32 *err)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_snd_shot_status *status;
    Uint16 value;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (handle == (SDSHOT)-1) {
        result = SDE_ERR_HANDLE_ILLEGAL_VALUE;
        goto exit;
    }
    if (err == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    if (err == (Uint32 *)-1) {
        result = SDE_ERR_PTR_ILLEGAL_VALUE;
        goto exit;
    }
    status = SD_SND_SHOT_STATUS(handle);
    sdSndMemReadUint16((Sint32)&status->err, &value);
    *err = value;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotGetErr, result);
    }
    return result;
}
