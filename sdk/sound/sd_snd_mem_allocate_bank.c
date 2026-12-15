#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdSndMemAllocateBank(const SDE_DATA_TYPE type, const Sint8 bank,
                             Sint32 adr, Sint32 size)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    /* the bank's entry in the driver's map, which lies in sound memory.
     * remote is its address there, not a pointer to read through */
    struct sd_bank_stat *remote;
    struct sd_bank_stat *local;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (bank < 0) {
        result = SDE_ERR_BANK_ILLEGAL_NUM;
        goto exit;
    }
    switch (type) {
    case SDE_DATA_TYPE_MIDI_SEQ_BANK:
        if (bank >= SD_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote =
            &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->midi_seq[bank];
        local = &sdgWrkPtr->bank_map.midi_seq[bank];
        break;
    case SDE_DATA_TYPE_MIDI_PRG_BANK:
        if (bank >= SD_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote =
            &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->midi_prg[bank];
        local = &sdgWrkPtr->bank_map.midi_prg[bank];
        break;
    case SDE_DATA_TYPE_MIDI_DRM_BANK:
        if (bank >= SD_DRM_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote =
            &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->midi_drm[bank];
        local = &sdgWrkPtr->bank_map.midi_drm[bank];
        break;
    case SDE_DATA_TYPE_SHOT_BANK:
        if (bank >= SD_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote = &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->shot[bank];
        local = &sdgWrkPtr->bank_map.shot[bank];
        break;
    case SDE_DATA_TYPE_PSTM_RING_BUF:
        if (bank >= SD_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote =
            &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->pstm_ring[bank];
        local = &sdgWrkPtr->bank_map.pstm_ring[bank];
        break;
    case SDE_DATA_TYPE_FX_PRG_BANK:
        if (bank >= SD_FX_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote = &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->fx_prg;
        local = &sdgWrkPtr->bank_map.fx_prg;
        break;
    case SDE_DATA_TYPE_FX_OUT_BANK:
        if (bank >= SD_FX_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote = &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->fx_out;
        local = &sdgWrkPtr->bank_map.fx_out;
        break;
    case SDE_DATA_TYPE_FX_PRG_WRK:
        if (bank >= SD_FX_BANK_MAX) {
            result = SDE_ERR_BANK_ILLEGAL_NUM;
            goto exit;
        }
        remote = &((struct sd_bank_map *)sdgWrkPtr->data_map_adr)->fx_prg_wrk;
        local = &sdgWrkPtr->bank_map.fx_prg_wrk;
        break;
    case SDE_DATA_TYPE_DRV:
    case SDE_DATA_TYPE_MULTI_UNIT:
    default:
        result = SDE_ERR_BANK_ILLEGAL_TYPE;
        goto exit;
    }
    sdSndMemWriteSint32((Sint32)&remote->adr, adr);
    sdSndMemWriteSint32((Sint32)&remote->size, size);
    local->adr = adr;
    local->size = size;
exit:
    if (0) {
        sdSysErrTrap((void *)sdSndMemAllocateBank, result);
    }
    return result;
}
