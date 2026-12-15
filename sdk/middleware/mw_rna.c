/* the middleware's sound renderers, mwRna 1.33 */
#include <mw_rna.h>
#include <mw_sdsb.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <sj.h>
#include <string.h>

#define MWRNA_MAX_OBJ 8
#define MWRNA_MAX_NCH 2
/* the places of MWRNA_SW_PLAY's and MWRNA_SW_AUTO's bits. their getters
 * shift the bit down to give 1 or 0 */
#define MWRNA_SW_PLAY_SHIFT 1
#define MWRNA_SW_AUTO_SHIFT 2
/* mwRnaInit and mwRnaFinish fill mwg_rna_zero_adpcm's first
 * MWRNA_ZERO_NWORD words with MWRNA_ZERO_ADPCM, four bytes of 4-bit
 * silence */
#define MWRNA_ZERO_NWORD (MWRNA_SLNT_BYTES / 4)
#define MWRNA_ZERO_ADPCM 0x80808080
/* a copy moves a multiple of MWRNA_DMA_BYTES bytes of each channel, the
 * multiple sdMemBlkTransfer's DMA takes */
#define MWRNA_DMA_BYTES 32
/* the most bytes of each channel one copy of silence moves */
#define MWRNA_SLNT_BYTES 0x800
/* a new renderer's sample rate, in hertz, and its bits a sample */
#define MWRNA_DEF_SFREQ 44100
#define MWRNA_DEF_BPS 16
/* startsmpl until mwRnaSetStartSmpl sets it */
#define MWRNA_DEF_STARTSMPL 0x2000
/* a playndata that no ndata reaches. the server sets it once it turns the
 * play switch on, and mwRnaStart replaces it with startsmpl */
#define MWRNA_NO_AUTOPLAY 0x7fffffff
/* how many times mwlRnaWaitTransEnd polls a copy, and the empty loops it
 * spins between polls */
#define MWRNA_WAIT_POLLS 200
#define MWRNA_WAIT_SPINS 5000
/* the kinds of extra value for the filter and a stream header, which follow
 * mw_sdsb.h's three. mwSbSetExPrm sets nothing for either */
#define MWRNA_PRM_FILTER 3
#define MWRNA_PRM_HEADER 4

/* lengths, counts and ring positions are in samples of one channel */
typedef struct mwrna_obj {
    Uint8 used;
    Uint8 stat; /* a set of MWRNA_SW_ bits */
    Uint8 maxnch;
    Uint8 nch;
    Uint8 ovrflw;
    /* 1 from a copy's start until mwlRnaAddWrPos or mwlRnaAddFlshPos counts
     * its samples */
    Uint8 copying;
    /* 1 from mwRnaFlush until the server turns the transfer switch off. the
     * server does once no copy runs and channel 0's joint holds under
     * MWRNA_DMA_BYTES bytes of data. turning the switch on clears it too */
    Uint8 flush;
    Uint8 pause;
    Sint32 bps; /* bits per sample */
    Sint32 sfreq;
    SJ sj[MWRNA_MAX_NCH];
    /* the chunk mwlRnaStartTrans took from each channel's joint.
     * mwlRnaAddWrPos gives back the chunks of nch channels, so nch must not
     * change while a copy runs */
    SJCK ck[MWRNA_MAX_NCH];
    Sint32 bufsize; /* each ring's length */
    Sint32 wrpos;
    Sint32 rdpos;
    Sint32 ndata; /* the samples copied to the rings that haven't played */
    struct mw_sb *snd;
    /* the samples the copy from the joints moves. mwlRnaAddWrPos counts them
     * and sets it to 0 */
    Sint32 trnsnsmpl;
    /* the ndata at which the server turns the play switch on, while
     * MWRNA_SW_AUTO is set */
    Sint32 playndata;
    Sint32 startsmpl;
    /* the samples played since the transfer switch turned on. nothing reads
     * it */
    Sint32 nplay;
    Sint32 ntotal; /* the samples copied since the transfer switch turned on */
    Sint32 flshpos; /* the ring position of the next copy of silence */
    /* the samples of silence copied since the transfer switch turned off */
    Sint32 nflsh;
    /* the samples the copy of silence moves. mwlRnaAddFlshPos counts them
     * and sets it to 0 */
    Sint32 flshnsmpl;
    /* 1 from a copy's start until mwlRnaIsCopyEnd sees every channel's
     * transfer finished */
    Sint32 trnsing;
    Sint32 outvol;
    Sint32 outpan[MWRNA_MAX_NCH];
    Sint32 fxch;
    Sint32 fxlev;
    Sint32 semi;
    Sint32 fine;
    Sint32 coff;
    Sint32 q;
    Sint32 direct;
    /* the MWRNA_SW_PLAY and MWRNA_SW_TRANS bits that were set when
     * mwRnaPause ran */
    Sint32 swsave;
    /* 1 while a call waits for a copy to end. the server passes the renderer
     * by meanwhile */
    Sint32 hold;
} MWRNA_OBJ;

static MWRNA_OBJ mwg_rna_obj[MWRNA_MAX_OBJ];

/* the sources of silence: mwg_rna_zero_adpcm at 4 bits, and mwg_rna_zero at
 * any other. a copy of silence starts at the first MWRNA_DMA_BYTES boundary
 * after the array's start. each array has that many bytes to spare for it */
static Sint32 mwg_rna_zero[(MWRNA_SLNT_BYTES + MWRNA_DMA_BYTES) / 4];
/* @bug the fill stops at MWRNA_ZERO_NWORD words, before the bytes to
 * spare. so a full copy of 4-bit silence ends in up to MWRNA_DMA_BYTES
 * bytes of 0, not 0x80 */
static Sint32 mwg_rna_zero_adpcm[(MWRNA_SLNT_BYTES + MWRNA_DMA_BYTES) / 4];
/* the timer's count before and after mwlRnaStartTrans starts its last
 * channel's copy. nothing reads them */
static Uint32 mwg_rna_tcnt[2];

/* mwRna's version and build time, as text. the pointer is volatile:
 * mwRnaInit's read of it stays in the code, though nothing uses the value */
const char *volatile mwg_rna_build =
    "\nmwRna Ver.1.33 Build:Mar 06 2000 17:12:29\n";
Sint32 mwg_rna_init = 0;
struct mw_sblib_vtbl *mwg_rna_lib = NULL;
void *mwg_rna_lib_arg = NULL;
/* mwg_rna_wait counts the polls of the last mwlRnaWaitTransEnd that found
 * the copy unfinished. mwg_rna_busy counts the server's checks that found a
 * copy of samples unfinished. the server zeroes it when it sees one finish.
 * nothing reads either */
Sint32 mwg_rna_wait = 0;
Sint32 mwg_rna_busy = 0;

void mwlRnaSetSvrInt(void)
{
}

void mwRnaInit(void)
{
    Sint32 i;
    Sint32 *p;
    Sint32 words;

    (void)mwg_rna_build;
    if (mwg_rna_init == 0) {
        mwRnaInitCs();
        memset(mwg_rna_obj, 0, sizeof(mwg_rna_obj));
        memset(mwg_rna_zero, 0, sizeof(mwg_rna_zero));
        p = mwg_rna_zero_adpcm;
        words = MWRNA_ZERO_NWORD;
        for (i = 0; i < words; i++) {
            *p++ = MWRNA_ZERO_ADPCM;
        }
        if (mwg_rna_lib == NULL) {
            mwg_rna_lib = mwSndGetLibHn();
        }
        mwg_rna_lib->init(mwg_rna_lib_arg);
        mwlRnaSetSvrInt();
        mwRnaErrEntryFunc(0, 0);
    }
    mwg_rna_init++;
}

void mwRnaFinish(void)
{
    Sint32 i;
    Sint32 *p;
    Sint32 words;

    mwg_rna_init--;
    if (mwg_rna_init == 0) {
        for (i = 0; i < MWRNA_MAX_OBJ; i++) {
            if (mwg_rna_obj[i].used == 1) {
                mwRnaStop(&mwg_rna_obj[i]);
            }
        }
        for (i = 0; i < MWRNA_MAX_OBJ; i++) {
            if (mwg_rna_obj[i].used == 1) {
                mwRnaDestroy(&mwg_rna_obj[i]);
            }
        }
        memset(mwg_rna_obj, 0, sizeof(mwg_rna_obj));
        memset(mwg_rna_zero, 0, sizeof(mwg_rna_zero));
        p = mwg_rna_zero_adpcm;
        words = MWRNA_ZERO_NWORD;
        for (i = 0; i < words; i++) {
            *p++ = MWRNA_ZERO_ADPCM;
        }
        mwg_rna_lib->finish();
        mwRnaFinishCs();
    }
}

void mwRnaSetSndLib(struct mw_sblib_vtbl *lib, void *arg)
{
    mwg_rna_lib = lib;
    mwg_rna_lib_arg = arg;
}

void mwlRnaSetInitMember(MWRNA_OBJ *rna)
{
    rna->stat = 0;
    rna->ovrflw = 0;
    rna->copying = 0;
    rna->flush = 0;
    rna->ndata = 0;
    rna->wrpos = 0;
    rna->rdpos = 0;
    rna->playndata = MWRNA_DEF_STARTSMPL;
    rna->startsmpl = MWRNA_DEF_STARTSMPL;
    rna->nplay = 0;
    rna->outvol = 0;
    rna->fxch = 0;
    rna->fxlev = MWRNA_FX_LVL_MIN;
    rna->semi = 0;
    rna->fine = 0;
    rna->coff = 0;
    rna->q = 0;
    rna->direct = 0;
    rna->hold = 0;
    rna->pause = 0;
    rna->swsave = 0;
}

MWRNA_OBJ *mwlRnaAlloc(void)
{
    MWRNA_OBJ *rna;
    Sint32 i;

    rna = 0;
    for (i = 0; i < MWRNA_MAX_OBJ; i++) {
        if (mwg_rna_obj[i].used == 0) {
            rna = &mwg_rna_obj[i];
            break;
        }
    }
    return rna;
}

MWRNA mwRnaCreate(SJ *sj, Sint32 nch)
{
    MWRNA_OBJ *rna;
    SJ *p;
    Sint32 imask;
    Sint32 i;

    if (nch < 1 || nch > MWRNA_MAX_NCH) {
        mwRnaErrCallFunc("E1201:mwRnaCreate Illigal parameter (MAXNCH)");
        return 0;
    }
    if ((p = sj) == 0) {
        mwRnaErrCallFunc("E1202:mwRnaCreate Illigal parameter (SJ)");
        return 0;
    }
    for (i = 0; i < nch; i++) {
        if (sj[i] == 0) {
            mwRnaErrCallFunc("E1202:mwRnaCreate Illigal parameter (SJ)");
            return 0;
        }
    }
    mwRnaLockCs(&imask);
    rna = mwlRnaAlloc();
    if (rna == 0) {
        mwRnaErrCallFunc("E1203:mwRnaCreate Not enough instance (MWRNA)");
    } else {
        rna->nch = nch;
        rna->maxnch = nch;
        for (i = 0; i < nch; i++) {
            rna->sj[i] = sj[i];
        }
        rna->snd = mwg_rna_lib->open_port(nch);
        if (rna->snd == 0) {
            mwRnaErrCallFunc("E1204:mwRnaCreate Cannot open MWSND");
            rna = 0;
        } else {
            mwlRnaSetInitMember(rna);
            mwRnaSetBitPerSmpl(rna, MWRNA_DEF_BPS);
            mwRnaSetSfreq(rna, MWRNA_DEF_SFREQ);
            mwRnaSetNumChan(rna, rna->nch);
            rna->bufsize = rna->snd->vtbl->get_buf_size(rna->snd);
            rna->used = 1;
        }
    }
    mwRnaUnlockCs(&imask);
    return rna;
}

void mwRnaDestroy(MWRNA rna)
{
    Sint32 imask;
    Sint32 i;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (rna->stat != 0) {
        mwRnaStop(rna);
    }
    rna->used = 0;
    for (i = 0; i < rna->maxnch; i++) {
        rna->sj[i] = 0;
    }
    rna->snd->vtbl->close_port(rna->snd);
    memset(rna, 0, sizeof(*rna));
    mwRnaUnlockCs(&imask);
}

void mwRnaStart(MWRNA rna)
{
    Sint32 imask;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (rna->stat != 0) {
        mwRnaStop(rna);
    }
    rna->stat = MWRNA_SW_AUTO;
    rna->playndata = rna->startsmpl;
    mwRnaSetTransSw(rna, 1);
    mwRnaUnlockCs(&imask);
}

void mwlRnaClearBuf(MWRNA_OBJ *rna)
{
    (void)rna;
}

void mwRnaStop(MWRNA rna)
{
    Sint32 imask;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (rna->stat != 0) {
        mwRnaLockCs(&imask);
        mwRnaSetPlaySw(rna, 0);
        mwRnaSetTransSw(rna, 0);
        mwlRnaClearBuf(rna);
        rna->pause = 0;
        rna->stat = 0;
        mwRnaUnlockCs(&imask);
    }
}

void mwRnaFlush(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (rna->flush != 1) {
        rna->flush = 1;
    }
}

Sint32 mwlRnaStartCopy(MWRNA_OBJ *rna, Sint32 ch, Sint32 dst, void *src,
                       Sint32 size)
{
    if (size <= 0) {
        return 0;
    }
    rna->snd->vtbl->trns(rna->snd, ch, dst, src, size);
    rna->trnsing = 1;
    return size;
}

/* 1 when every channel's transfer of the copy under way has finished, and 0
 * while one hasn't. it returns 1 once for each copy: with trnsing clear it
 * returns 0 */
Sint32 mwlRnaIsCopyEnd(MWRNA_OBJ *rna)
{
    Sint32 stat;
    Sint32 done[MWRNA_MAX_NCH];
    Sint32 ret;
    Sint32 i;

    if (rna->trnsing == 0) {
        return 0;
    }
    ret = 1;
    done[0] = done[1] = 1;
    for (i = 0; i < rna->nch; i++) {
        stat = rna->snd->vtbl->get_trns_stat(rna->snd, i);
        if (stat != SDE_MEMBLK_STAT_TRANSFER_FINISHED) {
            done[i] = 0;
        }
    }
    if (done[0] == 0 || done[1] == 0) {
        ret = 0;
    }
    if (ret == 1) {
        rna->trnsing = 0;
    }
    return ret;
}

/* move rdpos to channel 0's play position, rounded down to a multiple of
 * the samples in MWRNA_DMA_BYTES bytes. the samples played come off ndata. when
 * play has passed ndata, ndata becomes 0. with the transfer switch on, wrpos
 * then moves to rdpos and ovrflw is set */
void mwlRnaAddRdPos(MWRNA_OBJ *rna)
{
    Sint32 imask;
    Sint32 pos;
    Sint32 old;
    Sint32 n;
    Sint32 rest;
    Sint32 unit;

    mwRnaLockCs(&imask);
    old = rna->rdpos;
    pos = rna->snd->vtbl->get_play_pos(rna->snd, 0);
    unit = MWRNA_DMA_BYTES / rna->bps * 8;
    rna->rdpos = pos / unit * unit;
    n = rna->rdpos - old;
    if (n < 0) {
        n += rna->bufsize;
    }
    rest = rna->ndata - n;
    if (rest < 0) {
        rest = 0;
        n = rna->wrpos - old;
        if (mwRnaGetTransSw(rna) == 1) {
            rna->wrpos = rna->rdpos;
            rna->ovrflw = 1;
        }
    }
    rna->ndata = rest;
    rna->nplay += n;
    mwRnaUnlockCs(&imask);
}

void mwlRnaAddWrPos(MWRNA_OBJ *rna)
{
    SJCK ck;
    SJCK ck1;
    SJCK ck2;
    Sint32 i;
    Sint32 imask;

    mwRnaLockCs(&imask);
    for (i = 0; i < rna->nch; i++) {
        if (!rna->sj[i]) {
            mwRnaErrCallFunc("E1213:mwlRnaAddWrPos rna->sj=NULL");
        }
    }
    for (i = 0; i < rna->nch; i++) {
        ck.data = rna->ck[i].data;
        ck.len = rna->ck[i].len;
        SJ_SplitChunk(&ck, rna->trnsnsmpl * rna->bps / 8, &ck1, &ck2);
        SJ_PutChunk(rna->sj[i], SJ_LIN_FREE, &ck1);
        SJ_UngetChunk(rna->sj[i], SJ_LIN_DATA, &ck2);
    }
    rna->wrpos = (rna->wrpos + rna->trnsnsmpl) % rna->bufsize;
    rna->ndata += rna->trnsnsmpl;
    rna->ntotal += rna->trnsnsmpl;
    rna->trnsnsmpl = 0;
    mwRnaUnlockCs(&imask);
}

void mwlRnaAddFlshPos(MWRNA_OBJ *rna)
{
    rna->flshpos = (rna->flshpos + rna->flshnsmpl) % rna->bufsize;
    rna->nflsh += rna->flshnsmpl;
    rna->flshnsmpl = 0;
}

void mwlRnaWaitTransEnd(MWRNA_OBJ *rna)
{
    Sint32 i;
    Sint32 j;

    mwg_rna_wait = 0;
    for (i = 0; i < MWRNA_WAIT_POLLS; i++) {
        if (mwlRnaIsCopyEnd(rna) == 1) {
            break;
        }
        for (j = 0; j < MWRNA_WAIT_SPINS; j++) {
        }
        mwg_rna_wait++;
    }
    /* the test changes nothing. a wait that runs out returns just as one
     * that sees the copy finish */
    /* @bug each caller then counts a copy that may still run as done.
     * mwlRnaAddWrPos puts the copy's chunks on the joints' free lines, where
     * a writer can fill them before the copy has read them */
    if (i == MWRNA_WAIT_POLLS) {
        return;
    }
}

void mwRnaSetTransSw(MWRNA rna, Sint32 sw)
{
    Sint32 imask;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->hold = 1;
    if (rna->copying == 1) {
        mwlRnaWaitTransEnd(rna);
        if (mwRnaGetTransSw(rna) == 1) {
            mwlRnaAddWrPos(rna);
        } else {
            mwlRnaAddFlshPos(rna);
        }
        rna->copying = 0;
    }
    mwRnaLockCs(&imask);
    rna->hold = 0;
    if (sw == 0) {
        if (mwRnaGetTransSw(rna) != 0) {
            rna->flshpos = rna->wrpos;
            rna->nflsh = 0;
            rna->flshnsmpl = 0;
            rna->stat &= MWRNA_SW_PLAY | MWRNA_SW_AUTO;
        }
    } else if (sw == 1) {
        if (mwRnaGetTransSw(rna) != 1) {
            rna->wrpos = 0;
            rna->rdpos = 0;
            rna->ndata = 0;
            rna->flush = 0;
            rna->trnsing = 0;
            rna->nplay = 0;
            rna->ntotal = 0;
            rna->trnsnsmpl = 0;
            rna->ovrflw = 0;
            rna->flshpos = rna->wrpos;
            rna->nflsh = 0;
            rna->stat |= MWRNA_SW_TRANS;
        }
    }
    mwRnaUnlockCs(&imask);
}

void mwRnaSetPlaySw(MWRNA rna, Sint32 sw)
{
    Sint32 imask;

    if (!rna) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (sw == 0) {
        if (mwRnaGetPlaySw(rna) != 0) {
            rna->snd->vtbl->stop(rna->snd);
            rna->stat &= MWRNA_SW_TRANS | MWRNA_SW_AUTO;
        }
    } else if (sw == 1) {
        if (mwRnaGetPlaySw(rna) != 1) {
            rna->snd->vtbl->play(rna->snd);
            rna->stat |= MWRNA_SW_PLAY;
        }
    }
    mwRnaUnlockCs(&imask);
}

Sint32 mwlRnaStartTrans(MWRNA_OBJ *rna)
{
    Sint32 unit;
    Sint32 room;
    Sint32 n;
    Sint32 rest;
    Sint32 size;
    Sint32 i;
    char *src;
    Sint32 dst;

#ifdef NONMATCHING
    /* with an nch of 0, the last loop leaves size unset for the store after it.
     * GCC warns of that, so the GCC port sets it first */
    size = 0;
#endif
    unit = MWRNA_DMA_BYTES / rna->bps * 8;
    room = rna->bufsize - rna->ndata;
    room = room / unit * unit;
    for (i = 0; i < rna->nch; i++) {
        if (!rna->sj[i]) {
            mwRnaErrCallFunc("E1212:mwlRnaStartTrans rna->sj=NULL");
#ifdef NONMATCHING
            /* mwRnaCreate takes no null joint, so this never runs. the GCC port
             * passes over one rather than call through it */
            rna->ck[i].len = 0;
            continue;
#endif
        }
        rna->sj[i]->vtbl->GetChunk(rna->sj[i], SJ_LIN_DATA, room * rna->bps / 8,
                                   &rna->ck[i]);
    }
    if (rna->nch == 1) {
        n = rna->ck[0].len / rna->bps * 8;
    } else {
        n = (rna->ck[0].len < rna->ck[1].len ? rna->ck[0].len
                                             : rna->ck[1].len) /
            rna->bps * 8;
    }
    n = n < room ? n : room;
    n = n < (rest = rna->bufsize - rna->wrpos) ? n : rest;
    n = n / unit * unit;
    if (n <= 0) {
        for (i = 0; i < rna->nch; i++) {
            if (!rna->sj[i]) {
                mwRnaErrCallFunc("E1212:mwlRnaStartTrans rna->sj=NULL");
#ifdef NONMATCHING
                /* as above, the GCC port passes over a null joint */
                continue;
#endif
            }
            SJ_UngetChunk(rna->sj[i], SJ_LIN_DATA, &rna->ck[i]);
        }
        return 0;
    }
    for (i = 0; i < rna->nch; i++) {
        src = rna->ck[i].data;
        dst = rna->wrpos;
        mwg_rna_tcnt[0] = syTmrGetCount();
        size = mwlRnaStartCopy(rna, i, dst, src, n);
        mwg_rna_tcnt[1] = syTmrGetCount();
    }
    rna->trnsnsmpl = size;
    return rna->trnsnsmpl;
}

Sint32 mwlRnaInsrtSlntDat(MWRNA_OBJ *rna)
{
    Sint32 n;
    Sint32 room;
    Sint32 lim;
    Sint32 unit;
    Sint32 rest;
    Sint32 dst;
    Sint32 size;
    Sint32 *zero;
    Sint32 i;

#ifdef NONMATCHING
    /* with an nch of 0, the loop below leaves size unset for the store after
     * it. GCC warns of that, so the GCC port sets it first */
    size = 0;
#endif
    room = rna->bufsize - rna->ndata - rna->nflsh;
    unit = MWRNA_DMA_BYTES / rna->bps * 8;
    n = room / unit * unit;
    n = n < (rest = rna->bufsize - rna->flshpos) ? n : rest;
    n = n < (lim = MWRNA_SLNT_BYTES / rna->bps * 8) ? n : lim;
    n = n / unit * unit;
    if (n <= 0) {
        return 0;
    }
    if (rna->bps == 4) {
        zero = mwg_rna_zero_adpcm;
    } else {
        zero = mwg_rna_zero;
    }
    zero =
        (Sint32 *)(((Uint32)zero + MWRNA_DMA_BYTES) & ~(MWRNA_DMA_BYTES - 1));
    for (i = 0; i < rna->nch; i++) {
        dst = rna->flshpos;
        size = mwlRnaStartCopy(rna, i, dst, zero, n);
    }
    rna->flshnsmpl = size;
    return rna->flshnsmpl;
}

void mwlRnaExecSvrHndl(MWRNA_OBJ *rna)
{
    if (rna->hold == 1) {
        return;
    }
    if (mwRnaGetTransSw(rna) == 1 && rna->copying == 1) {
        if (mwlRnaIsCopyEnd(rna) == 1) {
            mwlRnaAddWrPos(rna);
            rna->copying = 0;
            mwg_rna_busy = 0;
        } else {
            mwg_rna_busy++;
        }
    }
    if (rna->flush == 1 && rna->copying == 0) {
        if (rna->sj[0]->vtbl->GetNumData(rna->sj[0], SJ_LIN_DATA) <
            MWRNA_DMA_BYTES) {
            mwRnaSetTransSw(rna, 0);
            rna->flush = 0;
        }
    }
    if (mwRnaGetPlaySw(rna) == 1) {
        mwlRnaAddRdPos(rna);
    }
    if (mwRnaGetTransSw(rna) == 1) {
        if (rna->copying == 0 && mwlRnaStartTrans(rna) > 0) {
            rna->copying = 1;
        }
    } else if (mwRnaGetPlaySw(rna) == 1 && rna->nflsh < rna->bufsize) {
        if (rna->copying == 1 && mwlRnaIsCopyEnd(rna) == 1) {
            mwlRnaAddFlshPos(rna);
            rna->copying = 0;
        }
        if (rna->copying == 0 && mwlRnaInsrtSlntDat(rna) > 0) {
            rna->copying = 1;
        }
    }
    if (rna->stat == (MWRNA_SW_AUTO | MWRNA_SW_TRANS) &&
        rna->ndata >= rna->playndata && rna->pause == 0) {
        mwRnaSetPlaySw(rna, 1);
        rna->playndata = MWRNA_NO_AUTOPLAY;
    }
    if (rna->stat == (MWRNA_SW_AUTO | MWRNA_SW_PLAY) && rna->ndata == 0) {
        mwRnaSetPlaySw(rna, 0);
        mwlRnaClearBuf(rna);
    }
}

void mwRnaExecServer(void)
{
    Sint32 imask;
    Uint32 i;

    mwRnaLockCs(&imask);
    for (i = 0; i < MWRNA_MAX_OBJ; i++) {
        if (mwg_rna_obj[i].used == 1) {
            mwlRnaExecSvrHndl(&mwg_rna_obj[i]);
        }
    }
    mwRnaUnlockCs(&imask);
}

void mwRnaPause(MWRNA rna)
{
    Sint32 imask;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (rna->pause == 0) {
        rna->swsave =
            (mwRnaGetPlaySw(rna) << MWRNA_SW_PLAY_SHIFT) | mwRnaGetTransSw(rna);
        mwlRnaAddRdPos(rna);
        mwRnaSetPlaySw(rna, 0);
        rna->pause = 1;
        if (rna->copying == 1) {
            rna->hold = 1;
            mwRnaUnlockCs(&imask);
            mwlRnaWaitTransEnd(rna);
            mwRnaLockCs(&imask);
            rna->hold = 0;
        }
        mwRnaAdjustBuf(rna);
    }
    mwRnaUnlockCs(&imask);
}

void mwRnaContinue(MWRNA rna)
{
    Sint32 imask;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (rna->pause == 1) {
        if (rna->swsave != 0 && rna->swsave != MWRNA_SW_TRANS) {
            mwRnaSetPlaySw(rna, 1);
        }
        rna->pause = 0;
    }
    mwRnaUnlockCs(&imask);
}

Sint32 mwRnaIsPause(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return 0;
    }
    return rna->pause;
}

void mwRnaAdjustBuf(MWRNA rna)
{
    Sint32 pos;
    Sint32 imask;
    Sint32 adjusted;
    Sint32 n;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwRnaLockCs(&imask);
    if (rna->copying == 1) {
        if (mwRnaGetTransSw(rna) == 1) {
            mwlRnaAddWrPos(rna);
        } else {
            mwlRnaAddFlshPos(rna);
        }
        rna->copying = 0;
    }
    if (rna->rdpos == 0) {
        goto done;
    }
    if (rna->ndata > 0) {
        pos = rna->rdpos;
        n = rna->snd->vtbl->adjst_buf_pause(rna->snd, pos, &adjusted);
        if (rna->swsave == MWRNA_SW_PLAY) {
            rna->flshpos =
                (rna->flshpos + rna->bufsize - adjusted) % rna->bufsize;
        }
        rna->wrpos = (rna->wrpos + rna->bufsize - adjusted) % rna->bufsize;
        rna->rdpos = rna->rdpos + n - adjusted;
        rna->ndata -= n;
    }
done:
    mwRnaUnlockCs(&imask);
}

Sint32 mwRnaDiscardData(MWRNA rna, Sint32 nsmpl)
{
    Sint32 imask;
    Sint32 unit;
    Sint32 n;
    Sint32 nbyte;
    Sint32 size;
    Sint32 dropped;
    Sint32 i;
    SJCK ck[MWRNA_MAX_NCH];
    SJCK ck1;
    SJCK ck2;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return 0;
    }
    if (mwRnaGetPlaySw(rna) == 1) {
        mwRnaErrCallFunc("E1210:mwRnaDiscardData Play Switch is ON");
        return 0;
    }
    if (nsmpl <= 0) {
        return 0;
    }
    rna->hold = 1;
    if (rna->copying == 1) {
        mwlRnaWaitTransEnd(rna);
        if (mwRnaGetTransSw(rna) == 1) {
            mwlRnaAddWrPos(rna);
        } else {
            mwlRnaAddFlshPos(rna);
        }
        rna->copying = 0;
    }
    mwRnaLockCs(&imask);
    rna->hold = 0;
    unit = MWRNA_DMA_BYTES / rna->bps * 8;
    n = nsmpl / unit * unit;
    if (n > rna->ndata) {
        nbyte = (n - rna->ndata) * rna->bps / 8;
        SJ_GetChunk(rna->sj[0], SJ_LIN_DATA, nbyte, &ck[0]);
#ifdef NONMATCHING
        /* the GCC port takes sj[1]'s chunk only at two channels. the @bug
         * below takes it at one too */
        if (rna->nch > 1) {
            SJ_GetChunk(rna->sj[1], SJ_LIN_DATA, nbyte, &ck[1]);
        }
#else
        /* @bug at one channel this takes a chunk from sj[1] too. sj[1] is
         * null for a renderer created with one channel. for one created with
         * two, the loop below gives back only ck[0], so sj[1]'s chunk never
         * goes back */
        SJ_GetChunk(rna->sj[1], SJ_LIN_DATA, nbyte, &ck[1]);
#endif
        if (rna->nch == 1) {
            size = ck[0].len;
        } else {
            size = ck[0].len < ck[1].len ? ck[0].len : ck[1].len;
        }
        for (i = 0; i < rna->nch; i++) {
            SJ_SplitChunk(&ck[i], size, &ck1, &ck2);
            SJ_PutChunk(rna->sj[i], SJ_LIN_FREE, &ck1);
            SJ_UngetChunk(rna->sj[i], SJ_LIN_DATA, &ck2);
        }
        rna->ndata = rna->wrpos = 0;
        /* @bug for the emptied rings, the result counts a ring's whole length
         * rather than the ndata samples they held */
        dropped = size / rna->bps * 8 + rna->bufsize;
    } else {
        n = (rna->rdpos + n) % rna->bufsize;
        dropped = rna->snd->vtbl->adjst_buf_dscrd(rna->snd, n);
        rna->ndata -= dropped;
        rna->wrpos = rna->ndata % rna->bufsize;
    }
    rna->rdpos = 0;
    mwRnaUnlockCs(&imask);
    return dropped;
}

void mwRnaGetTime(MWRNA rna, Sint32 *ncount, Sint32 *tscale)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    mwlRnaAddRdPos(rna);
    *ncount = rna->ntotal - rna->ndata;
    *tscale = mwRnaGetSfreq(rna);
}

Sint32 mwRnaGetStat(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->stat;
}

Sint32 mwRnaGetTransSw(MWRNA rna)
{
    Sint32 sw;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    sw = rna->stat & MWRNA_SW_TRANS;
    return sw;
}

Sint32 mwRnaGetPlaySw(MWRNA rna)
{
    Sint32 sw;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    sw = rna->stat & MWRNA_SW_PLAY;
    sw >>= MWRNA_SW_PLAY_SHIFT;
    return sw;
}

Sint32 mwRnaGetAutoSw(MWRNA rna)
{
    Sint32 sw;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    sw = rna->stat & MWRNA_SW_AUTO;
    sw >>= MWRNA_SW_AUTO_SHIFT;
    return sw;
}

Sint32 mwRnaGetNumData(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->ndata;
}

Sint32 mwRnaGetNumRoom(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->bufsize - rna->ndata;
}

void mwRnaSetNumChan(MWRNA rna, Sint32 nch)
{
    Sint32 i;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
#ifdef NONMATCHING
    /* only the GCC port refuses an nch below 1 */
    if (nch < 1) {
        mwRnaErrCallFunc("mwRnaSetNumChan requires at least one channel");
        return;
    }
#endif
    if (nch > rna->maxnch) {
        mwRnaErrCallFunc("E1211:mwRnaSetNumChan Illigal parameter(NCH>MAXNCH)");
        return;
    }
    rna->nch = nch;
    rna->snd->vtbl->set_num_chan(rna->snd, (Sint8)nch);
    if (nch == 1) {
        rna->outpan[0] = 0;
        rna->outpan[1] = 0;
    } else {
        rna->outpan[0] = -MWRNA_PAN_MAX;
        rna->outpan[1] = MWRNA_PAN_MAX;
    }
    for (i = 0; i < rna->nch; i++) {
        mwRnaSetOutPan(rna, i, rna->outpan[i]);
    }
}

void mwRnaSetStartSmpl(MWRNA rna, Sint32 smpl)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->startsmpl = smpl;
}

void mwRnaSetBitPerSmpl(MWRNA rna, Sint32 bps)
{
    Sint32 bytes;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
#ifdef NONMATCHING
    /* only the GCC port refuses a bps of 0 or less. the code below divides by
     * bps */
    if (bps <= 0) {
        mwRnaErrCallFunc("mwRnaSetBitPerSmpl requires a positive sample width");
        return;
    }
#endif
    bytes = rna->bufsize * rna->bps / 8;
    rna->bufsize = bytes / bps * 8;
    rna->snd->vtbl->set_bit_per_smpl(rna->snd, bps);
    rna->bps = bps;
}

void mwRnaSetSfreq(MWRNA rna, Sint32 sfreq)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->snd->vtbl->set_sfreq(rna->snd, sfreq);
    rna->sfreq = sfreq;
}

void mwRnaSetOutVol(MWRNA rna, Sint32 vol)
{
    Sint32 level;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (vol >= 0) {
        level = 0;
    } else if (vol <= MWRNA_VOL_MIN) {
        level = MWRNA_VOL_MIN;
    } else {
        level = vol;
    }
    rna->snd->vtbl->set_vol(rna->snd, level);
    rna->outvol = level;
}

void mwRnaSetOutPan(MWRNA rna, Sint32 ch, Sint32 pan)
{
    Sint32 level;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (pan < -MWRNA_PAN_MAX) {
        level = -MWRNA_PAN_MAX;
    } else if (pan > MWRNA_PAN_MAX) {
        level = MWRNA_PAN_MAX;
    } else {
        level = pan;
    }
    rna->snd->vtbl->set_pan(rna->snd, ch, level);
    rna->outpan[ch] = level;
}

void mwRnaSetFx(MWRNA rna, Sint32 ch, Sint32 lev)
{
    Sint32 level;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (ch < 0 || ch > MWRNA_FX_CH_MAX) {
        mwRnaErrCallFunc("E1207:mwRnaSetFx Illigal parameter (FXCH)");
        return;
    }
    if (lev < MWRNA_FX_LVL_MIN) {
        level = MWRNA_FX_LVL_MIN;
    } else if (lev > 0) {
        level = 0;
    } else {
        level = lev;
    }
    rna->snd->vtbl->set_ex_prm(rna->snd, MW_SB_EX_PRM_FX, ch, level);
    rna->fxch = ch;
    rna->fxlev = level;
}

void mwRnaSetPitch(MWRNA rna, Sint32 semi, Sint32 fine)
{
    Sint32 notes;
    Sint32 cents;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->snd->vtbl->set_ex_prm(rna->snd, MW_SB_EX_PRM_PITCH, semi, fine);
    rna->snd->vtbl->get_ex_prm(rna->snd, MW_SB_EX_PRM_PITCH, &notes, &cents);
    rna->semi = notes;
    rna->fine = cents;
}

void mwRnaSetDirectLevel(MWRNA rna, Sint32 lev)
{
    Sint32 level;

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    if (lev < MWRNA_FX_LVL_MIN) {
        level = MWRNA_FX_LVL_MIN;
    } else if (lev > 0) {
        level = 0;
    } else {
        level = lev;
    }
    rna->snd->vtbl->set_ex_prm(rna->snd, MW_SB_EX_PRM_DRCT_LVL, level, 0);
    rna->direct = level;
}

Sint32 mwRnaGetBitPerSmpl(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->bps;
}

Sint32 mwRnaGetSfreq(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->sfreq;
}

Sint32 mwRnaGetOutVol(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->outvol;
}

Sint32 mwRnaGetOutPan(MWRNA rna, Sint32 ch)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->outpan[ch];
}

void mwRnaGetFx(MWRNA rna, Sint32 *ch, Sint32 *lev)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        *ch = -1;
        *lev = -1;
        return;
    }
    *ch = rna->fxch;
    *lev = rna->fxlev;
}

void mwRnaGetPitch(MWRNA rna, Sint32 *semi, Sint32 *fine)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        *semi = -1;
        *fine = -1;
        return;
    }
    *semi = rna->semi;
    *fine = rna->fine;
}

Sint32 mwRnaGetDirectLevel(MWRNA rna)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return -1;
    }
    return rna->direct;
}

void mwRnaEntryErrFunc(MW_RNA_ERR_FUNC errfn, void *obj)
{
    mwRnaErrEntryFunc(errfn, obj);
}

Sint32 mwRnaIsOvrflw(MWRNA rna)
{
    return rna->ovrflw;
}

void mwRnaClearOvrflw(MWRNA rna)
{
    rna->ovrflw = 0;
}

void mwRnaSetFilter(MWRNA rna, Sint32 coff, Sint32 q)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->coff = coff;
    rna->q = q;
    rna->snd->vtbl->set_ex_prm(rna->snd, MWRNA_PRM_FILTER, coff, q);
}

void mwRnaGetFilter(MWRNA rna, Sint32 *coff, Sint32 *q)
{
    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    *coff = rna->coff;
    *q = rna->q;
}

void mwRnaSetStmHdInfo(MWRNA rna, char *hdinfo, Sint32 *result)
{
    Sint32 unused;
    Sint32 bps;
    Sint32 coff;
    Sint32 q;
    Sint32 fxch;
    Sint32 fxlev;
    Sint32 vol;
    Sint32 sfreq;
    Sint32 pan[MWRNA_MAX_NCH];

    if (rna == 0) {
        mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
        return;
    }
    rna->snd->vtbl->set_ex_prm(rna->snd, MWRNA_PRM_HEADER, (Sint32)hdinfo, 0);
    rna->snd->vtbl->get_ex_prm(rna->snd, MWRNA_PRM_HEADER, result, &unused);
    if (*result <= 0) {
        return;
    }
    bps = rna->snd->vtbl->get_bit_per_smpl(rna->snd);
    sfreq = rna->snd->vtbl->get_sfreq(rna->snd);
    vol = rna->snd->vtbl->get_vol(rna->snd);
    pan[0] = rna->snd->vtbl->get_pan(rna->snd, 0);
    pan[1] = rna->snd->vtbl->get_pan(rna->snd, 1);
    rna->snd->vtbl->get_ex_prm(rna->snd, MW_SB_EX_PRM_FX, &fxch, &fxlev);
    rna->snd->vtbl->get_ex_prm(rna->snd, MWRNA_PRM_FILTER, &coff, &q);
    mwRnaSetBitPerSmpl(rna, bps);
    mwRnaSetSfreq(rna, sfreq);
    rna->outvol = vol;
    rna->outpan[0] = pan[0];
    rna->outpan[1] = pan[1];
    rna->fxch = fxch;
    rna->fxlev = fxlev;
    rna->coff = coff;
    rna->q = q;
}
