#include <sd_work.h>
#include <sg_sd.h>

SDE_ERR sdShotClosePort(SDSHOT handle)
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
    sdShotStop(handle);
    sdShotResetPrm(handle);
    result = sdModuleClosePort((struct sd_port *)handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdgWrkPtr->shot_slot_used--;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotClosePort, result);
    }
    return result;
}
