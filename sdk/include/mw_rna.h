/* the middleware's sound renderers, mwRna 1.33. a renderer plays the samples
 * on its stream joints, one joint to a channel, through a sound buffer */
#ifndef MW_RNA_H
#define MW_RNA_H
#include <sg_xpt.h>
#include <sj.h>

/* an error function. obj is what mwRnaErrEntryFunc was given with it, and
 * msg the error's text */
typedef void (*MW_RNA_ERR_FUNC)(void *obj, const char *msg);

/* the function mwRnaErrEntryFunc was given, or null, and the obj it is
 * passed */
extern MW_RNA_ERR_FUNC mwg_rna_err_func;
extern void *mwg_rna_err_obj;
/* the text of the last error */
extern char mwg_rna_err_msg[256];

/* mwRnaInitCs and mwRnaFinishCs do nothing */
void mwRnaInitCs(void);
void mwRnaFinishCs(void);
/* save the interrupt mask in *mask, and mask every interrupt */
void mwRnaLockCs(Sint32 *mask);
/* set the interrupt mask to *mask again */
void mwRnaUnlockCs(const Sint32 *mask);

/* set the function that takes the renderers' errors, and the obj it is
 * passed. a null func clears both. either way it clears mwg_rna_err_msg */
void mwRnaErrEntryFunc(MW_RNA_ERR_FUNC func, void *obj);
/* format an error's text as sprintf does, into mwg_rna_err_msg. then pass
 * it to the function mwRnaErrEntryFunc was given, if any. nothing bounds
 * the text: it must fit mwg_rna_err_msg with its terminator */
void mwRnaErrCallFunc(const char *format, ...);

/* a sound library's calls, which mw_sdsb.h declares */
struct mw_sblib_vtbl;
typedef struct mwrna_obj *MWRNA;

/* mwRnaGetStat's bits. MWRNA_SW_TRANS is the transfer switch. while it is on,
 * the server copies each joint's samples to its channel's ring in the sound
 * buffer. MWRNA_SW_PLAY is the play switch. while it is on, the sound buffer
 * plays its rings. mwRnaStart sets MWRNA_SW_AUTO, which has the server work the
 * play switch */
#define MWRNA_SW_TRANS 1
#define MWRNA_SW_PLAY 2
#define MWRNA_SW_AUTO 4

/* the volume runs from MWRNA_VOL_MIN to 0, and a channel's pan from
 * -MWRNA_PAN_MAX to MWRNA_PAN_MAX. an effect level or the direct level runs
 * from MWRNA_FX_LVL_MIN to 0. an effect channel runs from 0 to
 * MWRNA_FX_CH_MAX */
#define MWRNA_VOL_MIN (-999)
#define MWRNA_PAN_MAX 15
#define MWRNA_FX_LVL_MIN (-45)
#define MWRNA_FX_CH_MAX 16

/* a call below that reports an error passes its text to mwRnaErrCallFunc.
 * each call given a null rna reports it and does nothing more, except
 * mwRnaIsOvrflw and mwRnaClearOvrflw. a getter then returns -1, unless its
 * comment says otherwise */

/* pairs of mwRnaInit and mwRnaFinish nest. the outermost mwRnaInit frees
 * every renderer, starts the sound library and clears the error function.
 * the outermost mwRnaFinish stops and destroys every renderer, then ends
 * the sound library */
void mwRnaInit(void);
void mwRnaFinish(void);

/* set the sound library the renderers use, and the arg the outermost
 * mwRnaInit passes its init. with none set, that mwRnaInit takes
 * mwSndGetLibHn's */
void mwRnaSetSndLib(struct mw_sblib_vtbl *lib, void *arg);

/* create a renderer of nch channels, 1 or 2. it plays the nch joints at sj,
 * in channel order. it starts stopped, at 16 bits a sample and 44100 Hz. it
 * reports a bad nch or a null joint, and returns null. it does the same
 * when no renderer is free, or when the sound library opens no port */
MWRNA mwRnaCreate(SJ *sj, Sint32 nch);
/* stop the renderer, close its port and free it. the joints stay the
 * caller's */
void mwRnaDestroy(MWRNA rna);

/* start the renderer, after stopping one that runs. it turns the transfer
 * switch on, and sets MWRNA_SW_AUTO. with that bit set, the server turns
 * the play switch on once the rings first hold mwRnaSetStartSmpl's samples.
 * it waits while the renderer is paused. it turns the switch off again once
 * the transfer switch is off and the rings hold no samples. mwRnaStop turns
 * both switches off and clears MWRNA_SW_AUTO */
void mwRnaStart(MWRNA rna);
void mwRnaStop(MWRNA rna);

/* have the server turn the transfer switch off once the joints run dry. it
 * does so when no copy runs and channel 0's joint holds under 32 bytes of
 * data */
void mwRnaFlush(MWRNA rna);

/* turn the transfer switch or the play switch on with an sw of 1, and off
 * with 0. any other sw changes neither. mwRnaSetTransSw first waits for a
 * copy under way to end. turning the transfer switch on empties the rings,
 * and restarts the counts mwRnaGetTime and mwRnaIsOvrflw read */
void mwRnaSetTransSw(MWRNA rna, Sint32 sw);
void mwRnaSetPlaySw(MWRNA rna, Sint32 sw);

/* advance every renderer, with every interrupt masked. with the transfer
 * switch on, a renderer copies samples from its joints to the rings. with
 * it off and the play switch on, it copies silence, up to a ring's length */
void mwRnaExecServer(void);

/* mwRnaPause turns the play switch off, waits for a copy under way, and
 * calls mwRnaAdjustBuf. mwRnaContinue turns the play switch on again if the
 * pause turned it off. mwRnaIsPause returns 1 between the two, else 0, and
 * 0 for a null rna */
void mwRnaPause(MWRNA rna);
void mwRnaContinue(MWRNA rna);
Sint32 mwRnaIsPause(MWRNA rna);

/* rotate the rings so that they start at the next sample to play. the
 * renderer's positions move to match. the rings turn in the sound buffer's
 * blocks, so play skips the samples before the next block boundary.
 * mwRnaPause calls it once the play switch is off */
void mwRnaAdjustBuf(MWRNA rna);

/* drop up to nsmpl of the samples next to play, in whole blocks, and return
 * the samples dropped. it counts them from the rings' start, where
 * mwRnaAdjustBuf puts the next sample to play. it reports a play switch
 * that is on, and returns 0. a null rna, or an nsmpl of 0 or less, returns
 * 0 too.
 *
 * when nsmpl passes the samples the rings hold, it empties the rings. it
 * drops the rest from the joints' data, the same samples from each. it then
 * returns the samples it dropped from one joint, plus a ring's whole
 * length */
/* @bug for the emptied rings, the result counts a ring's whole length
 * rather than the samples they held */
/* @bug in that case a renderer playing one channel takes a chunk from sj[1]
 * too. sj[1] is null for a renderer created with one channel, and one created
 * with two never gives that chunk back. the GCC port takes sj[1]'s chunk
 * only at two channels */
Sint32 mwRnaDiscardData(MWRNA rna, Sint32 nsmpl);

/* *ncount gets the samples played since the transfer switch turned on, and
 * *tscale the sample rate. a null rna leaves both as they were */
void mwRnaGetTime(MWRNA rna, Sint32 *ncount, Sint32 *tscale);
/* the MWRNA_SW_ bits that are set */
Sint32 mwRnaGetStat(MWRNA rna);
/* each switch, and MWRNA_SW_AUTO, as 1 or 0 */
Sint32 mwRnaGetTransSw(MWRNA rna);
Sint32 mwRnaGetPlaySw(MWRNA rna);
Sint32 mwRnaGetAutoSw(MWRNA rna);
/* the samples the rings hold that haven't played, and the samples of room
 * they have left */
Sint32 mwRnaGetNumData(MWRNA rna);
Sint32 mwRnaGetNumRoom(MWRNA rna);

/* set how many channels play, up to the nch the renderer was created with.
 * it reports a greater nch, and changes nothing. one channel's pan becomes
 * 0, and two channels' -MWRNA_PAN_MAX and MWRNA_PAN_MAX */
void mwRnaSetNumChan(MWRNA rna, Sint32 nch);
/* set the samples the rings must hold before play begins after the next
 * mwRnaStart. they are 0x2000 until then */
void mwRnaSetStartSmpl(MWRNA rna, Sint32 smpl);
/* set the bits of a sample. the middleware's sound buffers play 4, 8 or 16. it
 * rescales the rings' length in samples, but no position in them. so set
 * it while the transfer switch is off */
void mwRnaSetBitPerSmpl(MWRNA rna, Sint32 bps);
void mwRnaSetSfreq(MWRNA rna, Sint32 sfreq);
/* set the volume, which is held within MWRNA_VOL_MIN to 0 */
void mwRnaSetOutVol(MWRNA rna, Sint32 vol);
/* set channel ch's pan, which is held within -MWRNA_PAN_MAX to
 * MWRNA_PAN_MAX */
void mwRnaSetOutPan(MWRNA rna, Sint32 ch, Sint32 pan);
/* feed effect channel ch at level lev, which is held within
 * MWRNA_FX_LVL_MIN to 0. it reports a ch outside 0 to MWRNA_FX_CH_MAX, and
 * changes nothing */
void mwRnaSetFx(MWRNA rna, Sint32 ch, Sint32 lev);
/* move the pitch by semi semitones and fine cents. mwRnaGetPitch gives
 * them as the sound buffer holds them, within its limits */
void mwRnaSetPitch(MWRNA rna, Sint32 semi, Sint32 fine);
/* set the direct level, which is held within MWRNA_FX_LVL_MIN to 0 */
void mwRnaSetDirectLevel(MWRNA rna, Sint32 lev);

Sint32 mwRnaGetBitPerSmpl(MWRNA rna);
Sint32 mwRnaGetSfreq(MWRNA rna);
Sint32 mwRnaGetOutVol(MWRNA rna);
Sint32 mwRnaGetOutPan(MWRNA rna, Sint32 ch);
/* mwRnaGetFx and mwRnaGetPitch store -1 in both results for a null rna */
void mwRnaGetFx(MWRNA rna, Sint32 *ch, Sint32 *lev);
void mwRnaGetPitch(MWRNA rna, Sint32 *semi, Sint32 *fine);
Sint32 mwRnaGetDirectLevel(MWRNA rna);

/* mwRnaErrEntryFunc under another name */
void mwRnaEntryErrFunc(MW_RNA_ERR_FUNC errfn, void *obj);
/* mwRnaIsOvrflw returns 1 once play has passed the samples copied, with the
 * transfer switch on. mwRnaClearOvrflw makes it 0 again. rna must not be
 * null for either */
Sint32 mwRnaIsOvrflw(MWRNA rna);
void mwRnaClearOvrflw(MWRNA rna);
/* keep coff and q, and pass them to the sound buffer as the extra value of
 * kind 3. mwSbSetExPrm sets nothing for that kind. mwRnaGetFilter gives the
 * two as kept, and leaves its results alone for a null rna */
void mwRnaSetFilter(MWRNA rna, Sint32 coff, Sint32 q);
void mwRnaGetFilter(MWRNA rna, Sint32 *coff, Sint32 *q);
/* pass hdinfo to the sound buffer as the extra value of kind 4. then store
 * in *result what the sound buffer gives back for that kind, which from
 * mwSbGetExPrm is 0. for a result above 0, the renderer takes its settings from
 * the sound buffer. they are the sample bits and rate, the volume and pans, and
 * the effect and filter. a null rna leaves *result as it was */
void mwRnaSetStmHdInfo(MWRNA rna, char *hdinfo, Sint32 *result);

#endif
