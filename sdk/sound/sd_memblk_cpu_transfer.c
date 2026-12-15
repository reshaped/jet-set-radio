#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMemBlkCpuTransfer(SDMEMBLK handle, void *dst)
{
    SDE_ERR result;
    Sint32 mask;
    struct sd_memblk *blk;

    mask = get_imask();
    set_imask(IMASK_ALL);
    result = sdMemBlkCheck(handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    blk = (struct sd_memblk *)handle;
    blk->ended = FALSE;
    sdgWrkPtr->blocks.in_transfer = handle;
    sdgWrkPtr->blocks.transfers_started++;
    sdgWrkPtr->blocks.in_transfer = handle;
    result = sdMoveWrkMemToSndMem(blk->ptr, (Sint32)dst, blk->size,
                                  sdMemBlkEndTransferHandller, handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMemBlkCpuTransfer, result);
    }
    set_imask(mask);
    return result;
}
