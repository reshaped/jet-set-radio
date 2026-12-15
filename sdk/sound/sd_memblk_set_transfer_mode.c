#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE transfer_mode)
{
    Sint32 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr == NULL) {
        set_imask(mask);
        return SDE_ERR_NOTHING;
    }
    while (sdgWrkPtr->blocks.in_transfer != NULL) {
        sdSysServer();
    }
    sdgWrkPtr->transfer_mode = transfer_mode;
    set_imask(mask);
    return SDE_ERR_NOTHING;
}
