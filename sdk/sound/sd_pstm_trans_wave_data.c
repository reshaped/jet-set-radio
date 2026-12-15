#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* the record sdPstmTransferWaveData keeps of each channel's transfer.
 * pstm_transfer_callback takes it as its argument */
struct pstm_transfer {
    /* every call sets it to 1, and nothing reads it */
    Sint32 unk_00;
    Sint32 unk_04;
    SDMEMBLK blk;
    /* TRUE after a transfer to the ring buffer's start. the channel's next call
     * then copies the buffer's first long to just past its end */
    Sint32 head_copy_due;
};

static struct pstm_transfer pstm_transfers[SD_PSTM_PORT_NUM]
                                          [SDD_PSTM_PORT_SLOT_NUM];

static void pstm_transfer_callback(void *first_arg);

SDE_ERR sdPstmTransferWaveData(SDPSTM handle, const Sint8 target_slot,
                               SDMEMBLK memblk)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 ring_adr;
    Sint32 ring_size;
    Sint32 size_max;
    Sint32 data_sz;
    Sint32 transfer_adr;
    Uint32 head;
    Sint8 port;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL || memblk == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    port = ((struct sd_port_head *)handle)->port;
    ext = &sdgWrkPtr->pstm_ext[port];
    pstm_transfers[port][target_slot].unk_00 = 1;
    pstm_transfers[port][target_slot].blk = memblk;
    sdMemBlkSetRealUseCallback(memblk, pstm_transfer_callback,
                               &pstm_transfers[port][target_slot]);
    *&data_sz = ((struct sd_memblk *)memblk)->size;
    transfer_adr = ext->transfer_adr[target_slot];
    /* @bug target_slot indexes pstm_transfers above, before this test. the
     * test passes a target_slot below 0 */
    if (ext->slot_num <= target_slot) {
        result = SDE_ERR_PRM_OVER_RANGE;
        goto exit;
    }
    sdSndMemGetBankStat(SDE_DATA_TYPE_PSTM_RING_BUF,
                        ext->ring_bank[target_slot], &ring_adr, &ring_size);
    /* @bug the switch below has no default, so a pcm_type sdPstmPlay
     * refused and kept leaves size_max uninitialized. in the GCC port
     * size_max starts at the ring buffer's size */
#ifdef NONMATCHING
    size_max = ring_size;
#endif
    switch (ext->pcm_type) {
    case SDE_PCM_TYPE_4BIT_ADPCM:
        size_max = SD_PSTM_RING_MAX_ADPCM;
        break;
    case SDE_PCM_TYPE_8BIT_PCM:
        size_max = SD_PSTM_RING_MAX_8BIT;
        break;
    case SDE_PCM_TYPE_16BIT_PCM:
        size_max = SD_PSTM_RING_MAX_16BIT;
        break;
    }
    if (size_max < ring_size) {
        ring_size = size_max;
    }
    if (ring_size < ext->transfer_adr[target_slot] + data_sz) {
        result = SDE_ERR_PRM_OVER_RANGE;
        goto exit;
    }
    if (pstm_transfers[port][target_slot].head_copy_due == TRUE) {
        sdSndMemReadUint32(ring_adr, &head);
        sdSndMemWriteUint32(ring_adr + ring_size, head);
        pstm_transfers[port][target_slot].head_copy_due = FALSE;
    }
    if (ext->transfer_adr[target_slot] == 0) {
        pstm_transfers[port][target_slot].head_copy_due = TRUE;
    }
    /* @bug sdMemBlkTransfer's result goes untested. the channel's
     * transfer_adr advances even where the transfer fails */
    sdMemBlkTransfer(memblk, ring_adr + transfer_adr);
    ext->transfer_adr[target_slot] += data_sz;
    if (ext->transfer_adr[target_slot] == ring_size) {
        ext->transfer_adr[target_slot] = 0;
        ext->transfer_wraps[target_slot]++;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmTransferWaveData, result);
    }
    return result;
}

static void pstm_transfer_callback(void *first_arg)
{
    struct pstm_transfer *transfer = first_arg;
    SD_MEMBLK_CALLBACK_FUNC callback;
    void *arg;

    *&callback = ((struct sd_memblk *)transfer->blk)->set_callback;
    *&arg = (void *)((struct sd_memblk *)transfer->blk)->set_arg;
    sdMemBlkSetRealUseCallback(transfer->blk, callback, arg);
    sdMemBlkExecuteCallback(transfer->blk);
}
