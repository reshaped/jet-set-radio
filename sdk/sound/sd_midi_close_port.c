#include <sd_work.h>
#include <sg_sd.h>

SDE_ERR sdMidiClosePort(SDMIDI handle)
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
    result = sdMidiStop(handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    result = sdMidiResetPrm(handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    result = sdModuleClosePort((struct sd_port *)handle);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMidiClosePort, result);
    }
    return result;
}
