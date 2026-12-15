#include <math.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* a channel's format, in the bits of the play command's first byte above
 * the slot number */
#define PLAY_16BIT 0x00
#define PLAY_8BIT 0x10
#define PLAY_ADPCM 0x30
/* the filter Q the play command carries for a channel that isn't filtered */
#define PLAY_Q_THROUGH 0x80

/* samples at NOTE_0_FREQ hertz have note 0, and the note rises
 * OCTAVE_NOTES each time the rate halves. a note is NOTE_UNIT steps of fine
 * tune */
#define NOTE_0_FREQ 1411200.0F
#define OCTAVE_NOTES 12
#define NOTE_UNIT 256

SDE_ERR sdPstmPlay(SDPSTM handle, const SDE_PCM_TYPE pcm_type,
                   const Uint16 freq)
{
    static struct sd_host_cmd pstm_play_cmd;
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_pstm_port_ext *ext;
    Sint32 port;
    Sint32 type;
    Sint32 i;
    Sint8 base_note;
    Sint8 fine;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    sdPstmCalcHzToBaseNote(freq, &base_note, &fine);
    port = ((struct sd_port_head *)handle)->port;
    ext = &sdgWrkPtr->pstm_ext[port];
    /* @bug pcm_type is stored before the switch below tests it, so the port
     * keeps a pcm_type the call refuses. sdPstmIsTransferWaveData and
     * sdPstmTransferWaveData then find no size_max for it */
    ext->pcm_type = pcm_type;
    ext->freq = freq;
    if (ext->slot_num > SDD_PSTM_PORT_SLOT_NUM) {
        goto over_range;
    }
    switch (ext->pcm_type) {
    case SDE_PCM_TYPE_16BIT_LINEAR:
        type = PLAY_16BIT;
        break;
    case SDE_PCM_TYPE_8BIT_LINEAR:
        type = PLAY_8BIT;
        break;
    case SDE_PCM_TYPE_4BIT_ADPCM:
        type = PLAY_ADPCM;
        break;
    default:
    over_range:
        result = SDE_ERR_PRM_OVER_RANGE;
        goto exit;
    }
    for (i = 0; i < ext->slot_num; i++) {
        pstm_play_cmd.cmd = SD_HOST_CMD_PSTM_PLAY;
        pstm_play_cmd.prm[0] = ext->slot_no[i] | type;
        pstm_play_cmd.prm[1] = ext->ring_bank[i];
        pstm_play_cmd.prm[2] = ext->base[i].vol << 1;
        pstm_play_cmd.prm[3] = ext->base[i].pan;
        pstm_play_cmd.prm[4] = base_note;
        pstm_play_cmd.prm[5] = fine;
        pstm_play_cmd.prm[6] = ext->base[i].fx_ch;
        pstm_play_cmd.prm[7] = ext->base[i].fx_lev;
        pstm_play_cmd.prm[8] = ext->base[i].drct_lev;
        pstm_play_cmd.prm[9] = 0;
        if (ext->base_filter_lev[i] == SDD_PSTM_PORT_SLOT_FILTER_THROUGH) {
            pstm_play_cmd.prm[10] = 0;
            pstm_play_cmd.prm[11] = 0;
            pstm_play_cmd.prm[12] = PLAY_Q_THROUGH;
        } else {
            pstm_play_cmd.prm[10] = ext->base_filter_lev[i];
            pstm_play_cmd.prm[11] = ext->base_filter_lev[i] >> 8;
            pstm_play_cmd.prm[12] = ext->base_filter_q[i];
        }
        result = sdHostCmdSet(&pstm_play_cmd);
        if (result != SDE_ERR_NOTHING) {
            goto exit;
        }
        ext->unplayed[i] = FALSE;
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmPlay, result);
    }
    return result;
}

Sint32 sdPstmCalcHzToBaseNote(Float freq, Sint8 *base_note, Sint8 *fine)
{
    Float octaves;
    Float units;
    Sint32 count;

    *base_note = *fine = 0;
    octaves = log10(NOTE_0_FREQ / freq) / log10(2.0F);
    units = octaves * (OCTAVE_NOTES * NOTE_UNIT);
    count = (Sint32)units;
    *base_note = (count + ((NOTE_UNIT / 2) - 1)) / NOTE_UNIT;
    *fine = -count;
    return 0;
}
