#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmStopWrk(SDPSTM handle)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint8 port;
    Sint32 slot_max;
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
    slot_max = ext->slot_max;
    if (ext->on_mem == TRUE) {
        sdPstmOnMemStop(handle);
    }
    for (i = 0; i < slot_max; i++) {
        ext->unplayed[i] = TRUE;
        ext->transfer_adr[i] = 0;
        ext->transfer_wraps[i] = 0;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        /* @bug sdPstmStopWrk reports a failure to sdSysErrTrap as
         * sdPstmStop's, not its own */
        sdSysErrTrap((void *)sdPstmStop, result);
    }
    return result;
}
