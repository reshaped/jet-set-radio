#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmClosePort(SDPSTM handle)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 port;
    Sint32 i;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    port = ((struct sd_port_head *)handle)->port;
    ext = &sdgWrkPtr->pstm_ext[port];
    result = sdPstmStop(handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    sdPstmResetPrm(handle, SDD_PSTM_PORT_SLOT_ALL);
    /* @bug sdPstmResetPrm's result is dropped. result is still sdPstmStop's,
     * which passed the test above */
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    for (i = 0; i < ext->slot_max; i++) {
        sdgWrkPtr->pstm_slot_port[ext->slot_no[i]] = SD_PSTM_NONE;
        ext->slot_no[i] = SD_PSTM_NONE;
        ext->ring_bank[i] = SD_PSTM_NONE;
    }
    sdgWrkPtr->pstm_slot_used -= ext->slot_max;
    result = sdModuleClosePort((struct sd_port *)handle);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmClosePort, result);
    }
    return result;
}
