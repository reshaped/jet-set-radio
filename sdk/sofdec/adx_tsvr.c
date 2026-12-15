/* the server's work on one player. ADXT_ExecHndl runs its state's function,
 * then the error check. the callbacks here loop a player's stream, or move the
 * player on to the next file */
#include <sg_xpt.h>
#include <shinobi.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

void adx_meter_set_sfreq(struct adx_meter *meter, Sint32 sfreq);

/* a length past any joint's, so GetChunk takes all the data one chunk can
 * hold */
#define ADXT_ALL_DATA 0x7fffffff
/* maxdecsmpl, the most a decoder step decodes, starts as the samples
 * ADXT_STEP_CALLS server calls play. a stream without a loop takes half as
 * many */
#define ADXT_STEP_CALLS 3
/* after decoding ends, transfers stop when every output joint holds
 * fewer than this many bytes */
#define ADXT_TRANSFER_BYTES 32
/* the error check runs at most once in ADXT_CHECK_TENTHS tenths of a server
 * period */
#define ADXT_CHECK_TENTHS 8
/* a player stuck or short of input for more than svrfreq * ADXT_STALL_SECONDS
 * checks gets its error */
#define ADXT_STALL_SECONDS 5
/* how many times as long a player not yet playing may be short of input */
#define ADXT_EWAIT_PREP 4
#define ADXT_SMPL_LEN 2 /* the bytes of an output sample */
#define USEC_PER_SEC 1000000

/* the decoder's trap, which runs once decoding reaches the loop's end. it drops
 * the lp_skiplen bytes that follow the loop's end in the input. it then sets
 * the decoder to decode the loop again and to trap at its end. for a player
 * started from memory, the input starts again at the loop's start. a player
 * with no disc stream and its loop flag clear turns the trap off instead */
void adxt_trap_entry(void *obj)
{
    ADXT adxt = (ADXT)obj;
    ADXSJD sjd = adxt->sjd;
    SJ sji = adxt->sji;
    Sint32 lpspos;
    Sint32 lpsofst;
    Sint32 lpepos;
    SJCK ck;

    lpspos = ADXSJD_GetLpStartPos(sjd);
    lpsofst = ADXSJD_GetLpStartOfst(sjd);
    lpepos = ADXSJD_GetLpEndPos(sjd);
    /* the loop's end offset, which the trap reads and never uses */
    ADXSJD_GetLpEndOfst(sjd);
    if (adxt->stm == NULL && !adxt->lpflg) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, ADXT_NO_TRAP);
        return;
    }
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, adxt->lp_skiplen, &ck);
    if (ck.len < adxt->lp_skiplen) {
        ADXERR_CallErrFunc("E8101201: not enough data (adxt_trap_entry)\n");
    }
    sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
    ADXSJD_SetTrapCnt(sjd, 0);
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trap_samples = lpepos - lpspos);
    ADXSJD_SetTrapDtLen(sjd, lpsofst);
    ADXSJD_SetDecPos(sjd, lpspos);
    if (adxt->pmode == ADXT_PMODE_MEM) {
        sji->vtbl->Reset(sji);
        sji->vtbl->GetChunk(sji, SJ_LIN_DATA, lpsofst, &ck);
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
    }
    adxt->lpcnt++;
}

/* the end callback of a looping disc stream. it runs once the reads reach the
 * end of the sector the loop ends in. it seeks back to the sector that holds
 * the loop's start. with the loop flag clear, it turns the trap off instead.
 * the reads then run on to the stream's end */
void adxt_eos_entry(void *obj)
{
    ADXT adxt = (ADXT)obj;
    ADXSTM stm = adxt->stm;
    ADXSJD sjd = adxt->sjd;
    Sint32 lpsofst;

    lpsofst = ADXSJD_GetLpStartOfst(sjd);
    if (!adxt->lpflg) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, ADXT_NO_TRAP);
        ADXSTM_SetEos(adxt->stm, ADXT_NO_EOS);
        return;
    }
    ADXSTM_Seek(stm, lpsofst / ADXT_SCT_SIZE);
}

void adxt_set_outpan(ADXT adxt)
{
    Sint32 nch = ADXSJD_GetNumChan(adxt->sjd);

    if (nch == 1) {
        if (adxt->outpan[ADXT_CH_L] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_L, ADXT_PAN_CENTER);
        } else {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_L, adxt->outpan[ADXT_CH_L]);
        }
    } else {
        if (adxt->outpan[ADXT_CH_L] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_L, ADXT_PAN_LEFT);
        } else {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_L, adxt->outpan[ADXT_CH_L]);
        }
        if (adxt->outpan[ADXT_CH_R] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_R, ADXT_PAN_RIGHT);
        } else {
            ADXRNA_SetOutPan(adxt->rna, ADXT_CH_R, adxt->outpan[ADXT_CH_R]);
        }
    }
}

/* the trap of a stream that doesn't loop, which runs once decoding reaches its
 * sample total. while scan_next is set, it drops the leading end record and
 * every byte before the next ADX header. that header may lie in the input's
 * second data chunk, past the ring's end. the decoder then starts again on it.
 * scan_next clears when the record or the header is missing. it also clears
 * when one ADXSJD_ExecServer pass doesn't start the decoder. that pass needs
 * the whole header in one chunk of the input */
void adxt_scan_next(void *obj)
{
    ADXT adxt = (ADXT)obj;
    ADXSJD sjd = adxt->sjd;
    SJ sji = adxt->sji;
    SJCK a, tail_a, b, tail_b;
    Sint16 offset_b, offset_a;
    Sint16 pos_a, pos_b;
    Sint32 first, second;

    if (!adxt->scan_next) {
        return;
    }
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, ADXT_ALL_DATA, &a);
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, ADXT_ALL_DATA, &b);
    pos_a = pos_b = 0;
    if (ADX_DecodeEnd((Sint8 *)a.data + pos_a, a.len - pos_a, &offset_a) != 0) {
        adxt->scan_next = 0;
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &b);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &a);
        return;
    }
    pos_a += offset_a;
    first = ADX_FindHeader((Sint8 *)a.data + pos_a, a.len - pos_a, &offset_a);
    if (first == 0) {
        second = -1;
    } else {
        second = ADX_FindHeader((Sint8 *)b.data, b.len, &offset_b);
    }
    pos_a += offset_a;
    /* offset_b is unset when the first chunk holds the header, and nothing then
     * reads pos_b */
    pos_b += offset_b;
    if (first != 0 && second != 0) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &b);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &a);
        adxt->scan_next = 0;
    } else {
        if (first == 0) {
            sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &b);
            SJ_SplitChunk(&a, pos_a, &a, &tail_a);
            sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &a);
            sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &tail_a);
        } else {
            sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &a);
            SJ_SplitChunk(&b, pos_b, &b, &tail_b);
            sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &b);
            sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &tail_b);
        }
        ADXSJD_Stop(sjd);
        ADXSJD_Start(sjd);
        ADXSJD_ExecServer();
        if (ADXSJD_GetStat(sjd) != ADXSJD_STAT_DECODE) {
            adxt->scan_next = 0;
            return;
        }
        ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
        ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
        ADXSJD_SetTrapDtLen(sjd, 0);
        ADXSJD_SetTrapCnt(sjd, 0);
    }
}

/* set the player up once the decoder has read the stream's header. a loop traps
 * the decoder at its end. a disc stream's reads then stop at the end of the
 * sector the loop ends in */
void adxt_stat_decinfo(ADXT adxt)
{
    ADXSJD sjd = adxt->sjd;
    Sint32 sctsize = ADXT_SCT_SIZE;
    Sint32 stat;
    Sint32 sfreq;
    Sint32 nloop;
    Sint32 twoblksmpl;
    Sint32 lpeofst;
    Sint32 nch;
    Sint32 total;
    Sint32 eos_sector;
    Sint32 loopend;
    Sint32 bps;

    stat = ADXSJD_GetStat(sjd);
    if (stat != ADXSJD_STAT_DECODE) {
        return;
    }
    nch = ADXSJD_GetNumChan(sjd);
    if (nch > adxt->maxnch) {
        ADXERR_CallErrFunc(
            "E9081001: can't play %d ch data (maxch=%d) [adxt_stat_decinfo]\n",
            nch, adxt->maxnch);
        ADXT_Stop(adxt);
        return;
    }
    sfreq = ADXSJD_GetSfreq(sjd);
    nloop = ADXSJD_GetNumLoop(sjd);
    if (nloop > 0) {
        adxt->maxdecsmpl = sfreq / adxt->svrfreq * ADXT_STEP_CALLS;
    } else {
        adxt->maxdecsmpl = sfreq / adxt->svrfreq * ADXT_STEP_CALLS / 2;
    }
    twoblksmpl = ADXSJD_GetBlkSmpl(sjd) * 2;
    adxt->maxdecsmpl =
        (adxt->maxdecsmpl + twoblksmpl) / twoblksmpl * twoblksmpl;
    ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
    if (nloop > 0) {
        if (adxt->pmode == ADXT_PMODE_MEM) {
            adxt->lp_skiplen = 0;
        } else {
            lpeofst = ADXSJD_GetLpEndOfst(sjd);
            /* the bytes the reads to eos_sector take past the loop's end, the
             * rest of its sector. adxt_trap_entry drops them */
            adxt->lp_skiplen = sctsize - (lpeofst % sctsize);
            adxt->lp_skiplen %= sctsize;
            eos_sector = adxt->eos_sector = (lpeofst + sctsize - 1) / sctsize;
            /* @bug a player that ADXT_StartSj or ADXT_StartSeamless started has
             * no disc stream. when its stream has a loop, its null stm goes to
             * ADXSTM_SetEos and ADXSTM_EntryEosFunc, which write through it */
            ADXSTM_SetEos(adxt->stm, eos_sector);
            ADXSTM_EntryEosFunc(adxt->stm, adxt_eos_entry, adxt);
        }
        loopend = ADXSJD_GetLpEndPos(sjd);
        adxt->trap_samples = loopend;
        ADXSJD_SetTrapNumSmpl(sjd, loopend);
        ADXSJD_SetTrapDtLen(sjd, 0);
        ADXSJD_SetTrapCnt(sjd, 0);
        ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry, adxt);
    } else {
        if (adxt->stm != NULL) {
            ADXSTM_SetEos(adxt->stm, ADXT_NO_EOS);
        }
        ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
        ADXSJD_SetTrapDtLen(sjd, 0);
        ADXSJD_SetTrapCnt(sjd, 0);
        ADXSJD_EntryTrapFunc(sjd, adxt_scan_next, adxt);
    }
    sfreq = ADXSJD_GetSfreq(sjd);
    nch = ADXSJD_GetNumChan(sjd);
    total = ADXSJD_GetTotalNumSmpl(sjd);
    bps = ADXSJD_GetOutBps(sjd);
    ADXRNA_SetBitPerSmpl(adxt->rna, bps);
    ADXRNA_SetSfreq(adxt->rna, sfreq);
    ADXRNA_SetNumChan(adxt->rna, nch);
    ADXRNA_SetTotalNumSmpl(adxt->rna, total);
    ADXRNA_SetOutVol(adxt->rna, adxt->outvol);
    adxt_set_outpan(adxt);
    if (adxt->meter != NULL) {
        adx_meter_set_sfreq(adxt->meter, sfreq);
    }
    if (ADXSJD_GetFormat(sjd) == ADXB_FORMAT_SPSD) {
        ADXRNA_SetStmHdInfo(adxt->rna, ADXSJD_GetSpsdInfo(sjd));
    }
    ADXRNA_SetTransSw(adxt->rna, 1);
    adxt->stat = ADXT_STAT_PREP;
}

/* a stream can end before the sound output holds maxdecsmpl samples, so the
 * decoder's end starts play too. each call that finds the decoder at
 * ADXSJD_STAT_DECEND pads each output joint with zeros. more than one such call
 * comes only while pstwait_flag holds the player in ADXT_STAT_PREP */
void adxt_stat_prep(ADXT adxt)
{
    ADXSJD sjd = adxt->sjd;
    ADXRNA rna = adxt->rna;
    Sint32 ndata;
    Sint32 nroom;
    Sint32 nch;
    Sint32 i, bytes;
    SJ sjo;
    SJCK ck;

    ndata = ADXRNA_GetNumData(rna);
    nroom = ADXRNA_GetNumRoom(rna);
    if (ndata >= adxt->maxdecsmpl || nroom <= ADXSJD_GetBlkSmpl(sjd) ||
        ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_DECEND) {
        if (adxt->pstwait_flag == 0) {
            if (adxt->pause_flag == 0) {
                ADXRNA_SetPlaySw(rna, 1);
            }
            adxt->stat = ADXT_STAT_PLAYING;
        }
        adxt->pstready_flag = 1;
    }
    if (ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_DECEND) {
        nch = ADXT_GetNumChan(adxt);
        bytes = adxt->maxdecsmpl * nch * ADXT_SMPL_LEN;
        for (i = 0; i < nch; i++) {
            sjo = adxt->sjo[i];
            sjo->vtbl->GetChunk(sjo, SJ_LIN_FREE, bytes, &ck);
            memset(ck.data, 0, ck.len);
            sjo->vtbl->PutChunk(sjo, SJ_LIN_DATA, &ck);
        }
    }
}

void adxt_stat_playing(ADXT adxt)
{
    Sint32 i;
    Sint32 nch;

    if (ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_DECEND) {
        nch = ADXSJD_GetNumChan(adxt->sjd);
        for (i = 0; i < nch; i++) {
            if (adxt->sjo[i]->vtbl->GetNumData(adxt->sjo[i], SJ_LIN_DATA) >=
                ADXT_TRANSFER_BYTES) {
                break;
            }
        }
        if (i == nch) {
            ADXRNA_SetTransSw(adxt->rna, 0);
            adxt->stat = ADXT_STAT_DECEND;
        }
    }
}

void adxt_stat_decend(ADXT adxt)
{
    if (ADXRNA_GetNumData(adxt->rna) <= 0) {
        ADXRNA_SetPlaySw(adxt->rna, 0);
        adxt->stat = ADXT_STAT_PLAYEND;
    }
}

void adxt_stat_playend(ADXT adxt)
{
}

/* start the stream's decoding again, on a header at the input's front. a disc
 * stream's input is emptied and read again from the first sector. any other
 * input stays where it stands */
void adxt_RcvrReplay(ADXT adxt)
{
    Sint32 i;

    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    ADXSJD_Stop(adxt->sjd);
    if (adxt->stm != NULL) {
        ADXSTM_Stop(adxt->stm);
        adxt->sji->vtbl->Reset(adxt->sji);
    }
    for (i = 0; i < adxt->maxnch; i++) {
        adxt->sjo[i]->vtbl->Reset(adxt->sjo[i]);
    }
    if (adxt->stm != NULL) {
        ADXSTM_Seek(adxt->stm, 0);
        ADXSTM_Start(adxt->stm);
    }
    adxt_start_sj(adxt, adxt->sji);
    ADXCRS_Unlock();
}

/* @bug the players share last_count. after one player's check, every other
 * player skips its own for ADXT_CHECK_TENTHS tenths of a server period. when
 * they share one svrfreq, a pass of ADXT_ExecServer shorter than that checks
 * only its first player in use */
void ADXT_ExecErrChk(ADXT adxt)
{
    static Uint32 last_count = 0;
    /* adxt->stat is a state, not a character */
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    Sint32 stat = adxt->stat;
    register Uint32 count;
    Sint32 elapsed;
    Sint32 pos;
    Sint32 ndata;

    count = syTmrGetCount();
    elapsed = syTmrCountToMicro(syTmrDiffCount(last_count, count));
    if (elapsed < USEC_PER_SEC / adxt->svrfreq * ADXT_CHECK_TENTHS / 10) {
        return;
    }
    last_count = count;
    if (stat == ADXT_STAT_PLAYING && adxt->pause_flag == 0 &&
        ADXSJD_GetStat(adxt->sjd) != ADXSJD_STAT_DECEND) {
        pos = ADXSJD_GetDecNumSmpl(adxt->sjd);
        if (adxt->edecpos == pos) {
            adxt->edeccnt++;
            if (adxt->edeccnt > adxt->svrfreq * ADXT_STALL_SECONDS) {
                adxt->ercode = ADXT_ERR_SNDBLK;
            }
        } else {
            adxt->edeccnt = 0;
        }
        adxt->edecpos = pos;
        if (adxt->ercode != ADXT_ERR_OK) {
            /* ADXT_RMODE_REPLAY stops a stuck player rather than replay it */
            if (adxt->autorcvr == ADXT_RMODE_STOP ||
                adxt->autorcvr == ADXT_RMODE_REPLAY) {
                ADXT_Stop(adxt);
            }
            if (adxt->autorcvr != ADXT_RMODE_NOACT) {
                adxt->ercode = ADXT_ERR_OK;
                adxt->edeccnt = 0;
            }
        }
    } else {
        adxt->edeccnt = 0;
    }
    if (stat >= ADXT_STAT_DECINFO && stat <= ADXT_STAT_PLAYING &&
        adxt->pause_flag == 0 &&
        ADXSJD_GetStat(adxt->sjd) != ADXSJD_STAT_DECEND) {
        if (adxt->sji != NULL) {
            ndata = adxt->sji->vtbl->GetNumData(adxt->sji, SJ_LIN_DATA);
        } else {
            ndata = 0;
        }
        if (ndata < ADXT_MIN_BUFDATA) {
            adxt->eshrtcnt++;
            if (stat == ADXT_STAT_PLAYING) {
                if (adxt->eshrtcnt > adxt->svrfreq * ADXT_STALL_SECONDS) {
                    adxt->ercode = ADXT_ERR_SHRTBUF;
                }
            } else {
                if (adxt->eshrtcnt >
                    adxt->svrfreq * ADXT_STALL_SECONDS * ADXT_EWAIT_PREP) {
                    adxt->ercode = ADXT_ERR_SHRTBUF;
                }
            }
            if (adxt->ercode != ADXT_ERR_OK) {
                if (adxt->autorcvr == ADXT_RMODE_STOP) {
                    ADXT_Stop(adxt);
                } else if (adxt->autorcvr == ADXT_RMODE_REPLAY) {
                    adxt_RcvrReplay(adxt);
                }
                if (adxt->autorcvr != ADXT_RMODE_NOACT) {
                    adxt->ercode = ADXT_ERR_OK;
                    adxt->eshrtcnt = 0;
                }
            }
        } else {
            adxt->eshrtcnt = 0;
        }
    } else {
        adxt->eshrtcnt = 0;
    }
    /* a disc stream's failed read takes autorcvr's recovery, but sets no
     * error code */
    if (adxt->stm != NULL) {
        if (ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_ERROR) {
            if (adxt->autorcvr == ADXT_RMODE_STOP) {
                ADXT_Stop(adxt);
            } else if (adxt->autorcvr == ADXT_RMODE_REPLAY) {
                adxt_RcvrReplay(adxt);
            }
            if (adxt->autorcvr != ADXT_RMODE_NOACT) {
                adxt->ercode = ADXT_ERR_OK;
                adxt->eshrtcnt = 0;
            }
        }
    }
}

void ADXT_ExecHndl(ADXT adxt)
{
    if (adxt->stat == ADXT_STAT_PLAYING) {
        adxt_stat_playing(adxt);
    } else if (adxt->stat == ADXT_STAT_DECINFO) {
        adxt_stat_decinfo(adxt);
    } else if (adxt->stat == ADXT_STAT_PREP) {
        adxt_stat_prep(adxt);
    } else if (adxt->stat == ADXT_STAT_DECEND) {
        adxt_stat_decend(adxt);
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        adxt_stat_playend(adxt);
    }
    ADXT_ExecErrChk(adxt);
}
