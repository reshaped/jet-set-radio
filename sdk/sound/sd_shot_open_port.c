#include <sd_work.h>
#include <sg_sd.h>

SDE_ERR sdShotOpenPort(SDSHOT *handle)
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
    /* @bug the test is for equality only. sdSysSetSlotMax can lower
     * shot_slot_max below shot_slot_used. no open fails the test while
     * shot_slot_used is above shot_slot_max */
    if (sdgWrkPtr->shot_slot_used == sdgWrkPtr->shot_slot_max) {
        result = SDE_ERR_MODULE_SLOT_NO_ENOUGH;
        goto exit;
    }
    result = sdModuleOpenPort(handle, SD_PORT_KIND_SHOT);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdgWrkPtr->shot_slot_used++;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotOpenPort, result);
    }
    return result;
}
