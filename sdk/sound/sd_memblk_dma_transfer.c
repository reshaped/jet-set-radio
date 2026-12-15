#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>

/* a DMA as sdlG2DmaHistory records it. start_time is in microseconds.
 * result is syG2DmaTrigger's, even where syG2DmaSetPrm failed */
struct dma_record {
    Uint32 g2_adr;
    void *ptr;
    Sint32 size;
    Uint32 start_time;
    SYE_G2_ERR result;
    Uint8 unk_14[0xc];
};
#define DMA_RECORDS 256
/* a DMA's size must be a multiple of DMA_UNIT bytes */
#define DMA_UNIT 32

/* how many calls of syG2DmaSetPrm and syG2DmaTrigger have failed */
Sint32 sdlMemBlkG2DmaErrNum = 0; /* NOLINT(misc-use-internal-linkage) */
/* the records of the last DMA_RECORDS DMAs, in a ring. sdlG2DmaHistoryIndex
 * indexes the entry the next DMA overwrites */
struct dma_record
    sdlG2DmaHistory[DMA_RECORDS]; /* NOLINT(misc-use-internal-linkage) */
Sint32 sdlG2DmaHistoryIndex; /* NOLINT(misc-use-internal-linkage) */

static void memblk_count_g2_error(void);

SDE_ERR sdMemBlkDmaTransfer(SDMEMBLK handle, Sint32 dst_adr)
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
    if (blk->size & (DMA_UNIT - 1)) {
        result = SDE_ERR_PRM_ILLEGAL_VALUE;
        goto exit;
    }
    sdgG2LibResult = SYE_G2_ERR_NOTHING;
    blk->ended = FALSE;
    sdgG2LibResult =
        syG2DmaSetPrm(sdgWrkPtr->blocks.dma, (Sint8 *)SD_SND_MEM_BASE + dst_adr,
                      blk->ptr, blk->size, SYE_G2_DMA_DIR_ROOT_TO_G2, TRUE,
                      TRUE, sdMemBlkEndTransferHandller, blk);
    if (sdgG2LibResult != SYE_G2_ERR_NOTHING) {
        memblk_count_g2_error();
    }
    blk->start_time = syTmrCountToMicro(syTmrGetCount());
    sdgG2LibResult =
        syG2DmaTrigger(sdgWrkPtr->blocks.dma, SYE_G2_DMA_TRIGGER_CPU);
    if (sdgG2LibResult != SYE_G2_ERR_NOTHING) {
        memblk_count_g2_error();
    }
    sdgWrkPtr->blocks.in_transfer = handle;
    sdgWrkPtr->blocks.transfers_started++;
    sdlG2DmaHistory[sdlG2DmaHistoryIndex].g2_adr = dst_adr + SD_SND_MEM_BASE;
    sdlG2DmaHistory[sdlG2DmaHistoryIndex].ptr = blk->ptr;
    sdlG2DmaHistory[sdlG2DmaHistoryIndex].size = blk->size;
    sdlG2DmaHistory[sdlG2DmaHistoryIndex].start_time = blk->start_time;
    sdlG2DmaHistory[sdlG2DmaHistoryIndex].result = sdgG2LibResult;
    sdlG2DmaHistoryIndex = (sdlG2DmaHistoryIndex + 1) % DMA_RECORDS;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMemBlkDmaTransfer, result);
    }
    set_imask(mask);
    return result;
}

static void memblk_count_g2_error(void)
{
    sdlMemBlkG2DmaErrNum++;
}
