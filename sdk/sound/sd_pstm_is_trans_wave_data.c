#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmIsTransferWaveData(SDPSTM handle, const Sint8 target_slot,
                                 const Sint32 data_sz, Bool *flg)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 ring_size;
    Sint32 cur_adr;
    Sint32 ring_adr;
    Sint32 size_max;
    Sint32 room;
    Sint32 transfer_adr;
    Sint8 port;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (flg == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    *flg = FALSE;
    port = ((struct sd_port_head *)handle)->port;
    ext = &sdgWrkPtr->pstm_ext[port];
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
    if (ext->unplayed[target_slot] == TRUE) {
        if (ring_size < data_sz) {
            result = SDE_ERR_PRM_OVER_RANGE;
            goto exit;
        }
        room = ring_size;
    } else {
        sdPstmGetCurAdr(handle, target_slot, &cur_adr);
        transfer_adr = ext->transfer_adr[target_slot];
        if (transfer_adr <= cur_adr) {
            room = cur_adr - transfer_adr;
        } else {
            room = ring_size - transfer_adr;
        }
    }
    *flg = (data_sz <= room) ? TRUE : FALSE;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmIsTransferWaveData, result);
    }
    return result;
}
