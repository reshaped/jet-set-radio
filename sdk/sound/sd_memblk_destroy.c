#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdMemBlkDestroy(SDMEMBLK handle)
{
    SDE_ERR result;
    Sint32 mask;
    SDE_MEMBLK_STAT stat;
    Sint32 i;
    struct sd_memblk *blk = (struct sd_memblk *)handle;

    mask = get_imask();
    set_imask(IMASK_ALL);
    result = sdMemBlkCheck(handle);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    result = sdMemBlkGetStat(handle, &stat);
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
    switch (stat) {
    case SDE_MEMBLK_STAT_TRANSFER_REMAIN:
        /* a search for the block among those that wait. nothing reads its
         * result */
        for (i = 0; i < SDD_MEMBLK_QUEUE_NUM; i++) {
            if (sdgWrkPtr->blk_queue.entries[i].blk == handle) {
                break;
            }
        }
        break;
    case SDE_MEMBLK_STAT_TRANSFER_PROGRESS:
        /* @bug the loop has no exit. it reads stat but never tests it */
        for (;;) {
            sdMemBlkGetStat(handle, &stat);
        }
    default:
        break;
    }
    if (blk->tag == SD_MEMBLK_MADE) {
        blk->tag = SD_MEMBLK_FREE;
        sdgWrkPtr->blocks.made--;
    } else {
        result = SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
exit:
    set_imask(mask);
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMemBlkDestroy, result);
    }
    return result;
}
