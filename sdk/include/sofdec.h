/* CRI's ADX sound library. ADXT, ADX talk, is its player. it plays through
 * the library's other parts: ADXSTM's disc streams, ADXSJD's and ADXB's
 * decoders, and ADXRNA's sound outputs. the Sofdec movie player's
 * records and calls come first, though nothing defines or calls them */
#ifndef SOFDEC_H
#define SOFDEC_H
#include <sg_mwply.h>
#include <sg_xpt.h>
#include <sj.h>

typedef struct {
    Sint32 mode;
    Sint32 frame;
    Sint32 count;
    Sint32 latency;
    Sint32 rsv[4];
} MWS_PLY_INIT_SFD;
typedef struct {
    Sint32 ftype;
    Sint32 max_bps;
    Sint32 max_width;
    Sint32 max_height;
    Sint32 nfrm_pool_wk;
    Sint8 *work;
    Sint32 wksize;
    Sint32 dtype;
} MWS_PLY_CPRM_SFD;
#define MWD_PLY_FTYPE_SFD 1
#define MWD_PLY_DTYPE_AUTO 0

void mwPlyPreInitSofdec(void);
void mwPlyInitSofdec(MWS_PLY_INIT_SFD *iprm);
void mwPlyFinishSofdec(void);
Sint32 mwPlyCalcWorkSofdec(Sint32 ftype, Sint32 max_bps, Sint32 max_width,
                           Sint32 max_height, Sint32 nfrm_pool_wk);
Sint32 mwPlyCalcWorkCprmSfd(MWS_PLY_CPRM_SFD *cprm);
MWPLY mwPlyCreateSofdec(MWS_PLY_CPRM_SFD *cprm);
void mwPlySetFastHalfpel(MWPLY mwply, Sint32 sw);
void mwPlySetDispPos(MWPLY mwply, Float lx, Float ly);
void mwPlySetDispSize(MWPLY mwply, Float sx, Float sy);
void mwPlySetBright(MWPLY mwply, Sint32 val);
void mwPlySetBrightOfst(MWPLY mwply, Sint32 val);
Sint32 mwPlyGetBright(MWPLY mwply);
Sint32 mwPlyGetBrightOfst(MWPLY mwply);

#define MWSFD_INT_STACK_WORDS 2048
extern Uint32 mwsfdg_intStack[MWSFD_INT_STACK_WORDS];

/* pairs of ADXT_Init and ADXT_Finish nest. the outermost ADXT_Init starts
 * the library's other parts, and frees every player. the outermost
 * ADXT_Finish ends those parts. ADXT_Reset runs the outermost ADXT_Init
 * again, whatever the count of calls, and leaves the count at 1 */
void ADXT_Init(void);
void ADXT_Reset(void);
void ADXT_Finish(void);
void ADXT_ExecServer(void);
/* the flag is 1 until set. while it is 1, the outermost ADXT_Init adds
 * ADXT_ExecServer to the vertical blank chain. any other flag leaves the
 * server's calls to the caller */
void ADXT_ConfigVsyncSvr(Sint32 flag);

/* the handles of a player's disc stream, its stream decoder and its sound
 * output */
typedef void *ADXSTM;
typedef struct adxsjd_obj *ADXSJD;
typedef void *ADXRNA;

/* how many players ADXT has, and the most channels one plays */
#define ADXT_MAX_OBJ 8
#define ADXT_MAX_NCH 2

/* a player */
typedef struct _adx_talk {
    Sint8 used;
    Sint8 stat; /* ADXT_STAT_STOP to ADXT_STAT_PLAYEND */
    Sint8 pmode; /* an ADXT_PMODE_ code, by the start that began the play */
    Sint8 maxnch;
    ADXSJD sjd;
    ADXSTM stm; /* the disc stream of a start from a file, or null */
    ADXRNA rna;
    SJ sjf; /* the input ring, which a disc stream or the LSC handle fills */
    SJ sji; /* the joint the decoder reads, or null while stopped */
    SJ sjo[ADXT_MAX_NCH]; /* each channel's output ring */
    Sint8 *ibuf;
    Sint32 ibuflen;
    Sint32 ibufxlen;
    Sint16 *obuf;
    Sint32 obufsize;
    Sint32 obufdist;
    /* ADXT_ExecServer's calls a second, as ADXT_SetSvrFreq sets */
    Sint32 svrfreq;
    Sint16 maxsct; /* the input ring's size, in sectors */
    /* the reload level, in sectors. a disc stream reads while the input ring
     * holds fewer. ADXT_StartSeamless makes it the LSC handle's flow limit */
    Sint16 minsct;
    Sint16 outvol;
    Sint16 outpan[ADXT_MAX_NCH];
    Sint32 maxdecsmpl;
    Sint32 lpcnt;
    Sint32 lp_skiplen;
    Sint32 trp;
    Sint32 wpos;
    Sint32 mofst;
    Sint16 ercode; /* an ADXT_ERR_ code */
    Sint32 edecpos;
    Sint16 edeccnt;
    Sint16 eshrtcnt;
    Sint8 lpflg;
    Sint8 autorcvr; /* an ADXT_RMODE_ code */
    Sint8 fltmode;
    Sint8 execflag;
    Sint8 pstwait_flag;
    Sint8 pstready_flag;
    Sint8 pause_flag;
    struct adx_meter *meter;
    SJ sj_in[ADXT_MAX_NCH];
    SJ sj_out[ADXT_MAX_NCH];
    Sint32 time_offset;
    Sint32 eos_sector;
    Sint32 trap_samples;
    void *lsc; /* the LSC handle a seamless start plays from */
    Sint8 scan_next;
} ADX_TALK;
typedef ADX_TALK *ADXT;
extern ADX_TALK adxt_obj[ADXT_MAX_OBJ];

/* ADXT_SetAutoRcvr's recoveries, which a player's error check takes on an
 * error. ADXT_RMODE_STOP, a new player's, stops the player.
 * ADXT_RMODE_REPLAY decodes the input again. a disc stream's input is read
 * again from its first sector. for ADXT_ERR_SNDBLK, ADXT_RMODE_REPLAY only
 * stops the player. after either recovery the error code is ADXT_ERR_OK */
#define ADXT_RMODE_STOP 1
#define ADXT_RMODE_REPLAY 2

/* ADXT_GetStat's states */
#define ADXT_STAT_STOP 0
#define ADXT_STAT_DECINFO 1 /* reading the stream's header */
#define ADXT_STAT_PREP 2 /* decoding, before it plays */
#define ADXT_STAT_PLAYING 3
#define ADXT_STAT_DECEND 4 /* decoded to the end, and still playing */
#define ADXT_STAT_PLAYEND 5 /* played to the end */

/* ADXT_GetErrCode's codes. ADXT_ERR_SHRTBUF is input that stayed short, and
 * ADXT_ERR_SNDBLK a count of decoded samples that stood still. the error
 * check, at ADXT_MIN_BUFDATA, says for how long */
#define ADXT_ERR_OK 0
#define ADXT_ERR_SHRTBUF (-1)
#define ADXT_ERR_SNDBLK (-2)
/* a player's pmode, by the call that started it. ADXT_StartMem and
 * ADXT_StartMemIdx set ADXT_PMODE_MEM, and ADXT_StartSeamless
 * ADXT_PMODE_LSC. adx_tlk.c names the other two */
#define ADXT_PMODE_MEM 2
#define ADXT_PMODE_LSC 4
/* the recovery that does nothing, and leaves the error code set */
#define ADXT_RMODE_NOACT 0
/* ADXT_SetOutPan's pans, from hard left to hard right */
#define ADXT_PAN_LEFT (-15)
#define ADXT_PAN_CENTER 0
#define ADXT_PAN_RIGHT 15
/* the pan that centers a mono stream and pans a stereo one hard left and
 * right */
#define ADXT_PAN_AUTO (-128)
/* a stereo stream's channels, as ADXT_SetOutPan takes them */
#define ADXT_CH_L 0
#define ADXT_CH_R 1
/* the error check, which the server runs on a player after each of its
 * steps. it runs only once 0.8 / svrfreq seconds have passed since it last
 * ran on any player.
 *
 * the input test counts a check that finds under ADXT_MIN_BUFDATA bytes of
 * input as short. a playing player gets ADXT_ERR_SHRTBUF after more than
 * 5 * svrfreq short checks in a row. one not yet playing gets it after 4
 * times as many. the decode test counts a check that finds no new sample
 * decoded. a playing player gets ADXT_ERR_SNDBLK after more than 5 * svrfreq
 * of those in a row.
 * neither test runs on a paused player, or on one whose decoder has
 * reached the stream's end.
 *
 * on either error, and while its disc stream is in ADXSTM_STAT_ERROR, the
 * player takes the recovery autorcvr names. nothing uses ADXT_EWAIT_NOTPLY */
/* @bug one player's check restarts the wait for every other, so of two
 * players in use one can go unchecked */
#define ADXT_MIN_BUFDATA 64
#define ADXT_EWAIT_NOTPLY 5
/* an ADX block of ADXT_BLK_LEN bytes holds ADXT_BLK_SMPL samples of one
 * channel, at 4 bits a sample */
#define ADXT_BLK_SMPL 32
#define ADXT_BLK_LEN 18
/* ADXT_NO_EOS is an end sector no read reaches, and ADXT_NO_TRAP a trap count
 * that sets no trap. adxt_start_sj sets a player's eos_sector and trap_samples
 * to them */
#define ADXT_NO_EOS 0x7fffffff
#define ADXT_NO_TRAP (-1)
/* a sector's bytes */
#define ADXT_SCT_SIZE 2048

/* create a player of up to maxnch channels, 1 or 2. it uses the worksize
 * bytes at work until ADXT_Destroy. from work's first 32-byte boundary,
 * each channel's output ring takes 16448 bytes. that is 8192 samples, and a
 * 64-byte repeat of the ring's start. the input ring takes the rest less its
 * 36-byte repeat, cut to whole 2048-byte sectors. it returns null when
 * every player is in use. it also returns null when it can't create a
 * joint, the decoder, the sound output or the LSC handle */
ADXT ADXT_Create(Sint32 maxnch, void *work, Sint32 worksize);
void ADXT_Destroy(ADXT adxt);
/* ADXT_StartAfs plays file fid of ADXF partition patid, and ADXT_StartFname
 * the file fname. each stops the player first. each reports a file that
 * won't open, and leaves the player stopped */
/* @bug on that failure each unlocks ADXCRS twice, as ADXT_StartMem and
 * ADXT_StartMemIdx do when no memory joint is free. from then until the
 * next outermost ADXT_Init, an outermost ADXCRS_Lock masks nothing */
void ADXT_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid);
void ADXT_StartFname(ADXT adxt, char *fname);
/* play the stream on sj, a joint of the caller's. the player reads sj until
 * ADXT_Stop, another start or ADXT_Destroy, and never destroys it */
void ADXT_StartSj(ADXT adxt, SJ sj);
/* ADXT_StartMem plays the ADX data in memory at adxdat. ADXT_StartMemIdx
 * plays file number no of the ACX archive at acx. a no outside the
 * archive's files only stops the player */
void ADXT_StartMem(ADXT adxt, void *adxdat);
void ADXT_StartMemIdx(ADXT adxt, void *acx, Sint32 no);
void ADXT_Stop(ADXT adxt);
/* ADXT_CheckHeader returns 1 if data starts with an ADX header, with the
 * header's length in *hdlen. ADXT_CheckEnd returns 1 if data starts with
 * the mark that ends a stream, with len in *endlen. each returns 0
 * otherwise, and stores nothing */
Sint32 ADXT_CheckHeader(Sint8 *data, Sint32 len, Sint32 *hdlen);
Sint32 ADXT_CheckEnd(Sint8 *data, Sint32 len, Sint32 *endlen);
/* add silence to the input joint's data, as ADX blocks of zero bytes for nch
 * channels. it takes each 18-byte block as 32 samples of one channel. it adds
 * up to samples samples, in whole blocks, as the joint has room. it returns
 * the samples added, or 0 with no input joint */
Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 samples);
Sint32 ADXT_GetStat(ADXT adxt);
void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale);
void ADXT_SetOutVol(ADXT adxt, Sint32 vol);
void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq);
void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rmode);
void ADXT_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj);
void ADXT_ExecHndl(ADXT adxt);
Sint32 ADXT_GetNumSmpl(ADXT adxt);
Sint32 ADXT_GetSfreq(ADXT adxt);
Sint32 ADXT_GetHeaderLen(ADXT adxt);
Sint32 ADXT_GetNumChan(ADXT adxt);
Sint32 ADXT_GetBps(ADXT adxt);
void ADXT_SetScanNext(ADXT adxt, Sint32 flag);
Sint32 ADXT_GetScanNext(ADXT adxt);
void ADXT_SetTimeOffset(ADXT adxt, Sint32 offset);
Sint32 ADXT_GetTimeCenti(ADXT adxt);
/* set the reload level to the sectors that seconds of sound fill. the sound
 * has nch channels of sfreq samples a second. it takes each 18-byte block as
 * 32 samples of one channel, and counts only whole blocks and whole sectors.
 * the level is at most the input ring's size */
void ADXT_SetReloadTime(ADXT adxt, Sint32 nch, Sint32 sfreq, float seconds);
/* the seconds of sound the input joint's data holds, at the stream's sample
 * rate. it takes each 18-byte block as 32 samples of one channel, whatever the
 * header's blklen. it counts only whole blocks of every channel. it returns 0
 * while the player is stopped or reading its header, or with no input joint */
float ADXT_GetTimeIbuf(ADXT adxt);
/* set channel ch's pan, ADXT_PAN_LEFT to ADXT_PAN_RIGHT or ADXT_PAN_AUTO. ch
 * must be 0 or 1. a ch of maxnch or more is reported, but the player keeps
 * its pan all the same. ADXT_PAN_AUTO takes effect when the player next
 * reads a stream's header. until then the sound output holds it as
 * ADXT_PAN_LEFT */
void ADXT_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan);
Sint32 ADXT_GetOutPan(ADXT adxt, Sint32 ch);
Sint32 ADXT_GetOutVol(ADXT adxt);
void ADXT_SetReloadSct(ADXT adxt, Sint32 minsct);
/* the whole sectors of data the input joint holds, or 0 with no input
 * joint */
Sint32 ADXT_GetNumSctIbuf(ADXT adxt);
Sint32 ADXT_IsIbufSafety(ADXT adxt);
Sint32 ADXT_IsCompleted(ADXT adxt);
/* ADXT_Pause pauses the player for an sw of 1, and resumes it for any
 * other. a pause turns the sound output's play switch off, and a player
 * not yet playing waits to play.
 *
 * ADXT_DiscardSmpl drops up to nsmpl samples from a paused player's sound
 * output, as mwRnaDiscardData does. it then runs ADXT_ExecServer once. it
 * returns the samples dropped, or 0 for a player that isn't paused.
 * ADXT_SetPauseBuf sets nothing, and returns 0x4000 */
void ADXT_Pause(ADXT adxt, Sint32 sw);
Sint32 ADXT_DiscardSmpl(ADXT adxt, Sint32 nsmpl);
Sint32 ADXT_SetPauseBuf(void);
Sint32 ADXT_GetErrCode(ADXT adxt);
void ADXT_ClearErrCode(ADXT adxt);
Sint32 ADXT_GetLpCnt(ADXT adxt);
void ADXT_SetLpFlg(ADXT adxt, Sint32 flg);
SJ ADXT_GetInputSj(ADXT adxt);
void ADXT_SetWaitPlayStart(ADXT adxt, Sint32 flg);
Sint32 ADXT_IsReadyPlayStart(ADXT adxt);
void ADXT_SetFx(ADXT adxt, Sint32 fxch, Sint32 fxlvl);
void ADXT_GetFx(ADXT adxt, Sint32 *fxch, Sint32 *fxlvl);
void ADXT_SetFilter(ADXT adxt, Sint32 coff, Sint32 q);
void ADXT_GetFilter(ADXT adxt, Sint32 *coff, Sint32 *q);
void ADXT_SetTranspose(ADXT adxt, Sint32 transps, Sint32 detune);
void ADXT_GetTranspose(ADXT adxt, Sint32 *transps, Sint32 *detune);
/* what the starts and stops share. adxt_start_sj starts decoding from the
 * input joint sji. adxt_start_stm starts the disc stream at adxt->stm, and
 * decodes the input ring it fills. adxt_stop stops the sound output and
 * the decoder, closes the disc stream and destroys a memory joint */
void adxt_start_sj(ADXT adxt, SJ sji);
void adxt_start_stm(ADXT adxt);
void adxt_stop(ADXT adxt);
/* seamless play, from the player's LSC handle. ADXT_EntryFname adds the
 * file fname to the handle's queue, and reports a file the queue won't
 * take. ADXT_StartSeamless plays the queue's files one after another, as
 * one stream. ADXT_SetSeamlessLpFlg sets the handle's loop flag, and
 * ADXT_GetNumStm returns the files in its queue */
void ADXT_EntryFname(ADXT adxt, char *fname);
void ADXT_StartSeamless(ADXT adxt);
void ADXT_SetSeamlessLpFlg(ADXT adxt, Sint32 flag);
Sint32 ADXT_GetNumStm(ADXT adxt);

void ADXF_ExecServer(void);
/* free every ADXF file, and forget every partition */
void ADXF_Init(void);
/* load partition ptid, 0 to 255, from the AFS archive fname. it reads the
 * archive's table of files into ptinfo. ptinfo must hold 22 bytes, and 2
 * more for each file the partition holds. ptinfo stays in use until ADXF_Init,
 * ADXF_Finish or the next load of ptid. the call runs the gdFs, ADXSTM and
 * ADXF servers itself until the table is read.
 *
 * the partition holds the archive's first nmax files, or all of them if it
 * has fewer. that count must be 1 to 65535. it keeps the first file's
 * sector and each file's size in whole sectors, 16 bits each.
 * ADXF_GetFileRange finds any other file's sector by adding up the sizes
 * before it. so each file must start where the one before it ends.
 *
 * it returns 0, or -3 for a ptid out of range or a null ptinfo. an archive
 * it can't find, open or read returns -1, and one whose header lists over
 * 65536 files -4. it reports each error */
Sint32 ADXF_LoadPartition(Sint32 ptid, char *fname, void *ptinfo, Sint32 nmax);
/* *fad gets the frame address of file flid of partition ptid, and *fnsct
 * its size in sectors. ptid must be a loaded partition. it returns 0. it
 * reports a ptid outside 0 to 255, or a flid outside the partition's files.
 * it then stores -1 in both and returns -3. the archives ADXF_AddPartition
 * added to the partition are searched first, newest first */
Sint32 ADXF_GetFileRange(Sint32 ptid, Sint32 flid, Sint32 *fad, Sint32 *fnsct);

/* 1 once a stereo decode has returned an odd count of blocks. the count is
 * odd when the stream ends between a pair's two blocks. nothing clears it */
extern Sint32 adxpd_internal_error;

/* ADX's critical sections. pairs of ADXCRS_Lock and ADXCRS_Unlock nest. the
 * outermost lock masks every interrupt, and the outermost unlock sets the
 * mask back. ADXCRS_Init sets the depth to 0 */
void ADXCRS_Init(void);
void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
/* decode nblk / 2 pairs of blocks at ibuf into obufl and obufr. a pair is a
 * left block and then a right, and each block gives 32 samples. k0 and k1
 * are ADX_GetCoefficient's. delayl and delayr hold each channel's last two
 * samples, newest first. the call stores the last two it decodes there. a
 * sample is clamped to 16 bits only where it is stored: the predictor keeps
 * its full value.
 *
 * it returns nblk, though it leaves an odd nblk's last block alone. a block
 * starts with its scale, a big-endian halfword. a scale with its top bit
 * set ends the stream. the call stops at that block, leaves the delays
 * as they were, and returns the blocks before it */
Sint32 ADX_DecodeSteFloat(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                          Sint16 *delayl, Sint16 *obufr, Sint16 *delayr,
                          Sint16 k0, Sint16 k1);
/* the float decoders' steps: a 4-bit code read as signed, times 65536.
 * AdxQtblFloat takes a code, 0 to 15. AdxQtblFloat0 takes a byte of two
 * codes and gives the high code's step, and AdxQtblFloat1 the low code's */
extern const Float AdxQtblFloat[16];
extern const Float AdxQtblFloat0[256];
extern const Float AdxQtblFloat1[256];
/* as ADX_DecodeSteFloat for one channel: nblk blocks at ibuf, into obuf */
Sint32 ADX_DecodeMono2(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *delay,
                       Sint16 k0, Sint16 k1);
/* the predictor's two coefficients for a filter that cuts off at cutoff hertz
 * at sample rate sfreq. k0 weighs the last sample and k1 the one before, both
 * in units of 1/4096 */
void ADX_GetCoefficient(Sint32 cutoff, Sint32 sfreq, Sint16 *k0, Sint16 *k1);
/* an ADX stream's fields are big-endian. a header starts with the halfword
 * ADX_MARK. the record that ends the stream's data starts with ADX_END_MARK */
#define ADX_MARK 0x8000
#define ADX_END_MARK 0x8001
/* ADX_FindHeader looks for ADX_MARK at each even offset in the len bytes at
 * data. it returns 0 with the mark's offset in *offset, or -1 with 0 there.
 *
 * ADX_DecodeEnd reads the record that ends a stream's data. *offset gets the
 * offset of what follows the record, and it returns 0. it returns -1 for a
 * len under 16, and -2 for a mark other than ADX_END_MARK */
Sint32 ADX_FindHeader(const Sint8 *data, Sint32 len, Sint16 *offset);
Sint32 ADX_DecodeEnd(const Sint8 *data, Sint32 len, Sint16 *offset);
/* read the header at hdr, of which hdrsize bytes are there. *dtofs gets the
 * data's offset from hdr. *total gets the samples of one channel, and *blksmpl
 * those of a block. it returns 0. it returns -1 for an hdrsize under 16, or -2
 * for a mark other than ADX_MARK. either error stores nothing */
Sint32 ADX_DecodeInfo(const Sint8 *hdr, Sint32 hdrsize, Sint16 *dtofs,
                      Sint8 *enc, Sint8 *bps, Sint8 *blklen, Sint8 *nch,
                      Sint32 *sfreq, Sint32 *total, Sint32 *blksmpl);
/* *cof gets the header's filter cutoff, in hertz, and it returns 0. it returns
 * -1 for an hdrsize under 18, or for data that starts before byte 18. it
 * returns -2 for a mark other than ADX_MARK */
Sint32 ADX_DecodeInfoExADPCM2(const Sint8 *hdr, Sint32 hdrsize, Sint16 *cof);
/* read the header's loop. *ins_nsmpl gets the header's insertion sample
 * count, and *nloop its loop count. for a count of 1 it stores the loop's
 * type, start and end, and returns 0. each pos is a sample, and each ofst
 * a byte offset. any other count returns -2.
 *
 * it returns -1 for an hdrsize under 48, or for data that starts before
 * byte 48. it returns -2 for a mark other than ADX_MARK. *nloop is 0 after
 * each of these three errors */
Sint32 ADX_DecodeInfoExLoop(const Sint8 *hdr, Sint32 hdrsize, Sint32 *ins_nsmpl,
                            Sint16 *nloop, Sint16 *type, Sint32 *start_pos,
                            Sint32 *start_ofst, Sint32 *end_pos,
                            Sint32 *end_ofst);
/* an SPSD header's two readers and nlsndStreamGetParam's parameter numbers.
 * nothing defines or calls the readers */
void *nlsndStreamGetHdInfo(void *info, Sint32 *hdsize);
#define NLSND_SFREQ 0
#define NLSND_BPS 1
#define NLSND_NSMPL 2
#define NLSND_DTLEN 3
#define NLSND_NCH 4
#define NLSND_CH_BYTE_1 5
#define NLSND_CH_BYTE_2 6
#define NLSND_CH0_BYTE_3_LOW 7
#define NLSND_CH0_BYTE_3_HIGH 8
#define NLSND_UNK_16 9
#define NLSND_UNK_1E 10
Sint32 nlsndStreamGetParam(void *info, Sint32 no, Sint16 ch);

/* ADX's expanders, which decode blocks of ADX data into samples. an
 * expander is stopped, started, decoding, or done. ADXPD_ExecHndl decodes
 * all of a started expander's blocks in one call */
typedef struct adxpd_obj *ADXPD;
#define ADXPD_STAT_STOP 0
#define ADXPD_STAT_PREP 1
#define ADXPD_STAT_EXEC 2
#define ADXPD_STAT_END 3
void ADXPD_Init(void);
ADXPD ADXPD_Create(void);
void ADXPD_SetCoef(ADXPD xpd, Sint32 sfreq, Sint32 cutoff);
void ADXPD_Destroy(ADXPD xpd);
Sint32 ADXPD_GetStat(ADXPD xpd);
/* give a stopped expander the blocks its next start decodes. they are nblk
 * blocks of one channel at ibuf, and decode into obuf. it returns 1 if the
 * expander was stopped and took them, else 0 */
Sint32 ADXPD_EntryMono(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf);
/* as ADXPD_EntryMono for two channels, into obufl and obufr. the blocks at
 * ibuf alternate, left first, and nblk counts both channels' */
Sint32 ADXPD_EntrySte(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                      Sint16 *obufr);
void ADXPD_Start(ADXPD xpd);
void ADXPD_Stop(ADXPD xpd);
void ADXPD_Reset(ADXPD xpd);
Sint32 ADXPD_GetNumBlk(ADXPD xpd);
void ADXPD_ExecHndl(ADXPD xpd);

/* ADX's basic decoders. one reads a stream's header, then decodes the
 * stream's data into a ring of samples for each channel. it decodes ADX
 * data through an expander. a decoder is stopped, started, decoding, or
 * done. ADXB_GetFormat gives the format of its data: one of these five */
typedef struct adxb_obj *ADXB;
#define ADXB_STAT_STOP 0
#define ADXB_STAT_PREP 1
#define ADXB_STAT_EXEC 2
#define ADXB_STAT_END 3
#define ADXB_FORMAT_ADX 0
#define ADXB_FORMAT_WAV 1
#define ADXB_FORMAT_SPSD 2
#define ADXB_FORMAT_AIFF 3
#define ADXB_FORMAT_AU 4
/* a decoder's two callbacks. before a step it calls its ADXB_GETWR, which
 * counts in samples of one channel. *wpos gets where in the ring the step
 * writes, and *nroom the room from there. *nleft gets what is left to
 * decode. the decoder uses nothing of the result. after the step it calls
 * its ADXB_ADDWR. wsize is the input bytes the step decoded, and wnsmpl the
 * samples it wrote for each channel */
typedef Sint16 *(*ADXB_GETWR)(void *obj, Sint32 *wpos, Sint32 *nroom,
                              Sint32 *nleft);
typedef void (*ADXB_ADDWR)(void *obj, Sint32 wsize, Sint32 wnsmpl);
void ADXB_Init(void);
/* create a decoder of up to maxnch channels. pcmbuf is the first channel's
 * ring of pcmbsize samples, and the second channel's starts pcmbdist
 * samples after it. a step can write up to a block past a ring's end. it
 * then copies those samples back to the ring's start. it returns null when
 * no decoder or no expander is free */
ADXB ADXB_Create(Sint32 maxnch, Sint16 *pcmbuf, Sint32 pcmbsize,
                 Sint32 pcmbdist);
void ADXB_Destroy(ADXB adxb);
/* read the header at hdr, in the format its first bytes name. it returns
 * the header's length, or 0 for a header no format's reader takes */
Sint32 ADXB_DecodeHeader(ADXB adxb, Sint8 *hdr, Sint32 size);
void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWR func, void *obj);
Sint16 *ADXB_GetPcmBuf(ADXB adxb);
Sint32 ADXB_GetFormat(ADXB adxb);
Sint32 ADXB_GetSfreq(ADXB adxb);
Sint32 ADXB_GetNumChan(ADXB adxb);
Sint32 ADXB_GetBps(ADXB adxb);
Sint32 ADXB_GetOutBps(ADXB adxb);
Sint32 ADXB_GetBlkSmpl(ADXB adxb);
Sint32 ADXB_GetBlkLen(ADXB adxb);
Sint32 ADXB_GetTotalNumSmpl(ADXB adxb);
Sint32 ADXB_GetCof(ADXB adxb);
Sint32 ADXB_GetLpInsNsmpl(ADXB adxb);
Sint32 ADXB_GetNumLoop(ADXB adxb);
Sint32 ADXB_GetLpStartPos(ADXB adxb);
Sint32 ADXB_GetLpStartOfst(ADXB adxb);
Sint32 ADXB_GetLpEndPos(ADXB adxb);
Sint32 ADXB_GetLpEndOfst(ADXB adxb);
Sint32 ADXB_GetStat(ADXB adxb);
/* give the decoder the data its next step decodes: ibuflen bytes at ibuf */
void ADXB_EntryData(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_Start(ADXB adxb);
void ADXB_Stop(ADXB adxb);
void ADXB_Reset(ADXB adxb);
Sint32 ADXB_GetDecDtLen(ADXB adxb);
Sint32 ADXB_GetDecNumSmpl(ADXB adxb);
void ADXB_ExecHndl(ADXB adxb);

/* ADX's stream decoders. one decodes a stream from an input joint, through
 * a basic decoder, into a joint for each channel. a decoder is stopped,
 * reading its stream's header, decoding, or done with the stream */
#define ADXSJD_STAT_STOP 0
#define ADXSJD_STAT_DECINFO 1
#define ADXSJD_STAT_DECODE 2
#define ADXSJD_STAT_DECEND 3
void ADXSJD_Init(void);
void ADXSJD_Finish(void);
/* create a decoder that reads sji, and writes each of maxnch channels to
 * its joint of sjo. sjo[0] must be a ring buffer joint. with two channels,
 * sjo[1]'s ring must start right after sjo[0]'s ring and its extra bytes.
 * it returns null when every decoder is in use */
/* @bug when no basic decoder is free, it sets a callback through the null
 * handle before it tests the handle and returns null */
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo);
void ADXSJD_Destroy(ADXSJD sjd);
Sint32 ADXSJD_GetStat(ADXSJD sjd);
void ADXSJD_SetInSj(ADXSJD sjd, SJ sji);
void ADXSJD_SetOutSj(ADXSJD sjd, Sint32 ch, SJ sjo);
void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 nsmpl);
void ADXSJD_Start(ADXSJD sjd);
void ADXSJD_Stop(ADXSJD sjd);
void ADXSJD_ExecHndl(ADXSJD sjd);
void ADXSJD_ExecServer(void);
Sint32 ADXSJD_GetDecDtLen(ADXSJD sjd);
Sint32 ADXSJD_GetDecNumSmpl(ADXSJD sjd);
void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 pos);
Sint32 ADXSJD_GetDecPos(ADXSJD sjd);
/* a function a decoder calls with each channel's new samples, the len bytes
 * at data. the decoder calls it before it puts them on the channel's joint.
 * ADXT_EntryPcmFunc sets the one of a player's decoder */
typedef void (*ADXSJD_PCM_FUNC)(void *obj, Sint32 channel, char *data,
                                Sint32 len);
void ADXT_EntryPcmFunc(ADXT adxt, ADXSJD_PCM_FUNC func, void *obj);
void ADXSJD_EntryPcmFunc(ADXSJD sjd, ADXSJD_PCM_FUNC func, void *obj);
/* the trap. a decoder keeps a trap count and a trap data length. each step
 * adds the samples it decodes to the count. it adds the input bytes it
 * decodes to the length. ADXSJD_SetTrapNumSmpl sets the trap at nsmpl samples,
 * and no step decodes past it. a negative nsmpl sets no trap. ADXSJD_Start
 * clears the trap, and sets the count and the length to 0.
 * ADXSJD_EntryTrapFunc sets func and obj. the decoder calls func with obj
 * after a step that leaves the count at or past the trap */
void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*func)(void *obj), void *obj);
void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 nsmpl);
Sint32 ADXSJD_GetTrapNumSmpl(ADXSJD sjd);
void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 cnt);
Sint32 ADXSJD_GetTrapCnt(ADXSJD sjd);
void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 len);
Sint32 ADXSJD_GetTrapDtLen(ADXSJD sjd);
Sint32 ADXSJD_GetFormat(ADXSJD sjd);
Sint32 ADXSJD_GetSfreq(ADXSJD sjd);
Sint32 ADXSJD_GetNumChan(ADXSJD sjd);
Sint32 ADXSJD_GetOutBps(ADXSJD sjd);
Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetBlkLen(ADXSJD sjd);
Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetCof(ADXSJD sjd);
Sint32 ADXSJD_GetNumLoop(ADXSJD sjd);
Sint32 ADXSJD_GetLpInsNsmpl(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd);
Sint32 ADXSJD_GetHeaderLen(ADXSJD sjd);
Sint32 ADXSJD_GetBps(ADXSJD sjd);
/* the first 64 bytes of an SPSD stream's header, as the decoder kept them */
char *ADXSJD_GetSpsdInfo(ADXSJD sjd);

/* ADX's error reports. ADXERR_Init clears the last error's text, and leaves
 * no error function. ADXERR_EntryErrFunc sets the function that takes the
 * errors, and the obj it is passed */
void ADXERR_Init(void);
void ADXERR_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj);
/* format an error's text as sprintf does, and pass it to the function
 * ADXERR_EntryErrFunc was given, if any. nothing bounds the text: it must
 * fit 256 bytes with its terminator */
#ifdef ADXERR_LEGACY_CALL
/* adx_link.c defines ADXERR_LEGACY_CALL to declare the call without its
 * parameters. SHC then passes that source's fmt and file name in
 * registers */
void ADXERR_CallErrFunc();
#else
void ADXERR_CallErrFunc(char *fmt, ...);
#endif

/* ADX's disc streams. a stream reads a gdFs file into its joint, sj. it
 * reads a run of sectors at a time, while ADXSTM_ExecServer is called. a
 * stream is stopped, reading, read to its end, or failed */
#define ADXSTM_STAT_STOP 1
#define ADXSTM_STAT_READ 2
#define ADXSTM_STAT_READEND 3
#define ADXSTM_STAT_ERROR 4
/* ADXSTM_Init frees every stream, and returns 1. ADXSTM_Finish does
 * nothing */
Sint32 ADXSTM_Init(void);
void ADXSTM_Finish(void);
/* start reading from the read position. the stream becomes
 * ADXSTM_STAT_READ, or ADXSTM_STAT_READEND at once when it has no bytes.
 * it returns 1 */
Sint32 ADXSTM_Start(ADXSTM stm);
/* stop the stream, close its file and free it. a null stm is ignored */
void ADXSTM_Close(ADXSTM stm);
/* advance each reading stream, between ADXCRS_Lock and ADXCRS_Unlock. a
 * read that ends puts its sectors on sj's data line. a stream whose read
 * position then reaches its end becomes ADXSTM_STAT_READEND.
 *
 * with no read under way, a stream starts one while sj's data line holds
 * under bufsize bytes. the read takes up to rdsize bytes of sj's free line.
 * it fills their whole sectors, but none past the end sector. a read that
 * gdFs fails makes the stream ADXSTM_STAT_ERROR. so does gdFs's
 * GDD_ERR_TRAYOPEND or GDD_ERR_UNITATTENT */
void ADXSTM_ExecServer(void);
/* set bufsize and rdsize, in bytes. each is the bytes sj has free when the
 * stream is opened, until then. it returns 1 */
Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 bufsize, Sint32 rdsize);
/* stop the read under way, if any. the stream becomes ADXSTM_STAT_STOP. the
 * room a stopped read took from sj's free line isn't put back */
void ADXSTM_Stop(ADXSTM stm);
/* move the read position to the stream's sector sct, or to its end if sct
 * is past that. it returns the read position */
Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 sct);
/* ADXSTM_SetEos sets the end sector, the read position no read passes. a
 * negative eossct sets the stream's end. ADXSTM_EntryEosFunc sets the
 * function the stream calls with obj when a read ends at the end sector. a
 * null func calls nothing */
void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
void ADXSTM_SetEos(ADXSTM stm, Sint32 eossct);
Sint32 ADXSTM_GetStat(ADXSTM stm);
/* each open returns a stopped stream that reads into sj, or null.
 * ADXSTM_OpenFname's stream is the file fname, and ADXSTM_OpenRange's the
 * nsct sectors from frame address fad. each reports a file or a range that
 * gdFs won't open. it returns null with no report when every stream is in
 * use */
/* @bug when every stream is in use, the file that open has just opened
 * stays open */
ADXSTM ADXSTM_OpenFname(char *fname, SJ sj);
ADXSTM ADXSTM_OpenRange(Sint32 fad, Sint32 nsct, SJ sj);
/* each looks the file fname up with gdFsGetDirInfo, and returns its result.
 * *fad gets the file's frame address. ADXSTM_GetFsizeSct's *fsize gets the
 * file's size in sectors, rounded up, and ADXSTM_GetFsizeByte's in bytes */
Sint32 ADXSTM_GetFad(const char *fname, Sint32 *fad);
Sint32 ADXSTM_GetFsizeSct(const char *fname, Sint32 *fsize);
Sint32 ADXSTM_GetFsizeByte(const char *fname, Sint32 *fsize);
/* *ofst gets the sectors the read position has moved since ADXSTM_Start.
 * it returns 1 */
Sint32 ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *ofst);

/* ADX's sound outputs, which are the middleware's renderers. each call
 * passes on to the mwRna call of its name, as ADXRNA_Create to
 * mwRnaCreate. mw_rna.h gives those calls' contracts. ADXRNA_Destroy stops
 * the renderer first. ADXRNA_GetNumRoom and ADXRNA_SetTotalNumSmpl call
 * nothing */
ADXRNA ADXRNA_Create(SJ *sjo, Sint32 nch);
void ADXRNA_Destroy(ADXRNA rna);
void ADXRNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale);
void ADXRNA_ExecServer(void);
void ADXRNA_Init(void);
void ADXRNA_Finish(void);
void ADXRNA_SetTransSw(ADXRNA rna, Sint32 sw);
void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 sw);
Sint32 ADXRNA_DiscardData(ADXRNA rna, Sint32 nsmpl);
Sint32 ADXRNA_GetNumData(ADXRNA rna);
/* 0x7fffffff, whatever rna holds, in adx_rnas_jgr.c, the one build of
 * adx_rnas.c that the programs link */
Sint32 ADXRNA_GetNumRoom(ADXRNA rna);
void ADXRNA_SetNumChan(ADXRNA rna, Sint32 nch);
void ADXRNA_SetSfreq(ADXRNA rna, Sint32 sfreq);
void ADXRNA_SetOutVol(ADXRNA rna, Sint32 vol);
void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);
void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps);
/* it does nothing */
void ADXRNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl);
/* mwRnaSetStmHdInfo's result: 0 from the middleware's sound buffers, and an
 * undefined value for a null rna */
Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, char *hdinfo);

/* nothing defines or calls the four functions below */
void UTY_MemsetDword(void *dst, Uint32 value, Uint32 nword);
void UTY_MemcpyDword(void *dst, const void *src, Uint32 nword);
void UTY_PushFr(void *save);
void UTY_PopFr(void *save);

#endif
