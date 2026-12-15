#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmSetUseSlotNum(SDPSTM handle, const Sint8 use_slot_num)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 port;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (use_slot_num < 1 || use_slot_num > SDD_PSTM_PORT_SLOT_NUM) {
        result = SDE_ERR_PRM_OVER_RANGE;
    } else {
        port = ((struct sd_port_head *)handle)->port;
        ext = &sdgWrkPtr->pstm_ext[port];
        if (use_slot_num < 0 || ext->slot_max < use_slot_num) {
            result = SDE_ERR_PRM_OVER_RANGE;
        } else {
            ext->slot_num = use_slot_num;
            sdPstmResetPrm(handle, SDD_PSTM_PORT_SLOT_ALL);
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmSetUseSlotNum, result);
    }
    return result;
}
