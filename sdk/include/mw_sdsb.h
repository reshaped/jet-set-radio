/* the middleware's sound buffers, mwSb 1.33. each plays one or two channels
 * of samples through a stream port of the sound library */
#ifndef MW_SDSB_H
#define MW_SDSB_H
#include <mw_sdbuf.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* how many sound buffers there are, and the most channels one plays */
#define MW_SB_NUM 8
#define MW_SB_CHAN_MAX 2
/* a channel's ring is MW_SB_RING_SIZE bytes of sound memory. mwSbTrns also
 * writes the ring's first MW_SB_EX_SIZE bytes just past its end. a ring
 * and the next lie MW_SB_RING_PITCH bytes apart */
#define MW_SB_RING_SIZE 0x4000
#define MW_SB_EX_SIZE 32
#define MW_SB_RING_PITCH 0x4040
/* the calls that rotate a ring move it in blocks of MW_SB_BLOCK_SIZE
 * bytes, of which a ring has MW_SB_BLOCK_NUM */
#define MW_SB_BLOCK_SIZE 256
#define MW_SB_BLOCK_NUM (MW_SB_RING_SIZE / MW_SB_BLOCK_SIZE)

/* mwSbSetVol's volume runs from MW_SB_VOL_MIN, the quietest, to 0. a volume
 * outside is taken as the nearer end */
#define MW_SB_VOL_MIN (-959)
/* a pan runs from -MW_SB_PAN_MAX to MW_SB_PAN_MAX */
#define MW_SB_PAN_MAX 15
/* an effect level or a direct level runs from MW_SB_LVL_MIN to 0. a level
 * outside is taken as the nearer end */
#define MW_SB_LVL_MIN (-42)
/* the effect level a sound buffer opens with */
#define MW_SB_FX_LVL_OPEN (-45)
/* the most semitones and the most cents a pitch moves, either way */
#define MW_SB_PITCH_NOTES_MAX 96
#define MW_SB_PITCH_CENTS_MAX 99
/* the sound library's own levels run from -MW_SB_SD_LVL_MAX to
 * MW_SB_SD_LVL_MAX */
#define MW_SB_SD_LVL_MAX 127

/* how mwSbSetExPrm interprets a and b for each kind */
#define MW_SB_EX_PRM_FX 0 /* the effect channel and the effect level */
#define MW_SB_EX_PRM_PITCH 1 /* the pitch's semitones and its cents */
#define MW_SB_EX_PRM_DRCT_LVL 2 /* the direct level, from a alone */

struct mw_sb;
/* the calls on the sound buffers as a whole. the renderers reach them
 * through this table, which mwSndGetLibHn returns. its first three words
 * are null, and nothing reads them */
struct mw_sblib_vtbl {
    void *unk_00[3];
    void (*init)(void *arg);
    void (*finish)(void);
    struct mw_sb *(*open_port)(Sint32 nch);
};
/* the calls on one sound buffer, which the renderers reach through its
 * vtbl. the first three words are null here too */
struct mw_sb_vtbl {
    void *unk_00[3];
    void (*close_port)(void *mwsnd);
    void (*play)(void *mwsnd);
    void (*stop)(void *mwsnd);
    Sint32 (*get_buf_size)(void *mwsnd);
    void (*set_num_chan)(void *mwsnd, Sint32 nch);
    Sint32 (*get_play_pos)(void *mwsnd, Sint32 ch);
    void (*set_sfreq)(void *mwsnd, Sint32 sfreq);
    Sint32 (*get_sfreq)(void *mwsnd);
    void (*set_bit_per_smpl)(void *mwsnd, Sint32 bits);
    Sint32 (*get_bit_per_smpl)(void *mwsnd);
    void (*set_vol)(void *mwsnd, Sint32 vol);
    Sint32 (*get_vol)(void *mwsnd);
    void (*set_pan)(void *mwsnd, Sint32 ch, Sint32 pan);
    Sint32 (*get_pan)(void *mwsnd, Sint32 ch);
    void (*set_ex_prm)(void *mwsnd, Sint32 kind, Sint32 a, Sint32 b);
    void (*get_ex_prm)(void *mwsnd, Sint32 kind, Sint32 *a, Sint32 *b);
    void (*trns)(void *mwsnd, Sint32 ch, Sint32 ofs, void *src, Sint32 nsmpl);
    Sint32 (*get_trns_stat)(void *mwsnd, Sint32 ch);
    Sint32 (*adjst_buf_pause)(void *mwsnd, Sint32 nsmpl, Sint32 *adjusted);
    Sint32 (*adjst_buf_dscrd)(void *mwsnd, Sint32 nsmpl);
};

/* a sound buffer. mwSbOpenPort fills it, and mwSbClosePort clears it */
struct mw_sb {
    /* the address of mwg_sb_vtbl while the sound buffer is open */
    const struct mw_sb_vtbl *vtbl;
    Sint32 used; /* 1 while it is open, and 0 otherwise */
    Sint32 max_chan; /* how many channels it was opened with */
    Sint32 num_chan; /* how many channels it plays */
    Sint32 bit_per_smpl; /* the bits of a sample: 4, 8 or 16 */
    Sint32 sfreq; /* the sample rate, in hertz */
    struct mw_snd_buf *buf[MW_SB_CHAN_MAX]; /* each channel's ring */
    /* the block that carries a channel's samples to its ring */
    SDMEMBLK trns_blk[MW_SB_CHAN_MAX];
    /* the block that repeats a ring's first bytes past its end */
    SDMEMBLK ex_blk[MW_SB_CHAN_MAX];
    SDPSTM port; /* the stream port */
    Sint32 unk_34;
    Sint32 ring_adr[MW_SB_CHAN_MAX]; /* each ring's address in sound memory */
    Sint32 ring_size; /* a ring's size in bytes */
    /* the samples from the nsmpl of the last mwSbAdjstBufPause or
     * mwSbAdjstBufDscrd to the next block boundary. at a boundary the first
     * counts none, and the second a whole block. a mwSbAdjstBufDscrd that
     * returns 0 leaves it alone */
    Sint32 pad_nsmpl;
    Sint32 vol; /* the volume mwSbSetVol last set */
    Sint32 pan[MW_SB_CHAN_MAX]; /* each channel's pan, from mwSbSetPan */
    Sint32 fx_ch; /* the effect channel mwlSbSetFx was last given */
    Sint32 fx_lvl; /* the effect level mwlSbSetFx was last given */
    Sint32 pitch_notes; /* the semitones mwlSbSetPitch last set */
    Sint32 pitch_cents; /* the cents mwlSbSetPitch last set */
    Sint32 drct_lvl; /* the direct level mwlSbSetDrctLvl was last given */
};

/* mwSb's version and build time, as text. the pointer is volatile:
 * mwSbInit's read of it stays in the code, though nothing uses the value */
extern const char *volatile mwg_sb_build;
/* the one table of each kind */
extern struct mw_sblib_vtbl mwg_sblib_vtbl;
extern struct mw_sb_vtbl mwg_sb_vtbl;
extern struct mw_sb mwg_sb_obj[MW_SB_NUM];
/* the scratch space of the calls that rotate a ring: two blocks */
extern Uint8 mwg_sb_pbuf[2 * MW_SB_BLOCK_SIZE];
/* three counts that mwlSbTrnsDat sets to 0. nothing reads them */
extern Uint32 mwg_sb_tcnt[3];

/* in the calls below, mwsnd is a sound buffer mwSbOpenPort returned, and ch
 * a channel, counted from 0. a call reports a sound library call that fails
 * by passing mwRnaErrCallFunc its name */

/* mark every sound buffer and every ring free. it uses nothing of arg */
void mwSbInit(void *arg);
/* mark every sound buffer free. it closes no stream port */
void mwSbFinish(void);
/* the first sound buffer that isn't open, or null. the call doesn't mark
 * the sound buffer open */
struct mw_sb *mwlSbAlloc(void);
/* open a sound buffer of nch channels, 1 or 2. each channel takes a ring
 * and two of the sound library's blocks. a stream port plays the rings.
 * bank 15's ring starts MW_SB_RING_PITCH bytes below the top of sound
 * memory. each lower bank's ring starts that far below the bank above's.
 *
 * the sound buffer opens at volume 0, with no pitch moved and effect level
 * MW_SB_FX_LVL_OPEN. its bits and its rate are 0 until set. the calls that
 * count samples divide by the bits, so set them before any of those.
 *
 * it returns null for a bad nch, and when no sound buffer or ring is free.
 * it also returns null when the sound library gives no block or no port.
 * it reports each of these. it also reports a bank the sound library won't
 * allocate, but goes on with the open */
/* @bug when the sound library opens no port, the channels' rings and their
 * ex_blk blocks stay taken, and each trns_blk given back reports E1229 */
struct mw_sb *mwSbOpenPort(Sint32 nch);
/* give back the sound buffer's rings, blocks and stream port, and mark it
 * free. a null mwsnd does nothing */
void mwSbClosePort(void *mwsnd);
/* send the sound driver the commands queued for it. a busy driver is not
 * reported. the call uses neither mwsnd nor playing */
void mwlSbFlushCmd(void *mwsnd, Sint32 playing);
/* start the stream port playing samples of the sound buffer's bits and
 * rate, and send the command at once */
void mwSbPlay(void *mwsnd);
/* stop the stream port, and send the command at once */
void mwSbStop(void *mwsnd);
/* how many samples a channel's ring holds */
Sint32 mwSbGetBufSize(void *mwsnd);
/* set how many channels play. the call then sets again the volume, the
 * pans and the extra values of all three kinds. one channel takes a pan of
 * 0, and two take -MW_SB_PAN_MAX and MW_SB_PAN_MAX */
void mwSbSetNumChan(void *mwsnd, Sint32 nch);
/* where in its ring channel ch plays, in samples. while channel 0 isn't
 * playing it returns 0 */
Sint32 mwSbGetPlayPos(void *mwsnd, Sint32 ch);
/* set the sample rate that mwSbPlay gives the stream port, in hertz */
void mwSbSetSfreq(void *mwsnd, Sint32 sfreq);
/* the sample rate mwSbSetSfreq set */
Sint32 mwSbGetSfreq(void *mwsnd);
/* set the bits of a sample: 4, 8 or 16 */
void mwSbSetBitPerSmpl(void *mwsnd, Sint32 bits);
/* the bits mwSbSetBitPerSmpl set */
Sint32 mwSbGetBitPerSmpl(void *mwsnd);
/* set every channel's volume. it stops at the first channel the sound
 * library refuses, and mwSbGetVol then still returns the volume before */
void mwSbSetVol(void *mwsnd, Sint32 vol);
/* the volume mwSbSetVol last set */
Sint32 mwSbGetVol(void *mwsnd);
/* set channel ch's pan, from -MW_SB_PAN_MAX to MW_SB_PAN_MAX */
void mwSbSetPan(void *mwsnd, Sint32 ch, Sint32 pan);
/* the pan mwSbSetPan last gave channel ch */
Sint32 mwSbGetPan(void *mwsnd, Sint32 ch);
/* make every channel feed effect channel ch at level lvl, from
 * MW_SB_LVL_MIN to 0 */
void mwlSbSetFx(void *mwsnd, Sint32 ch, Sint32 lvl);
/* store in *ch and *lvl what mwlSbSetFx was last given */
void mwlSbGetFx(void *mwsnd, Sint32 *ch, Sint32 *lvl);
/* move every channel's pitch by notes semitones and cents hundredths of
 * one. notes is held within MW_SB_PITCH_NOTES_MAX either way, and cents
 * within MW_SB_PITCH_CENTS_MAX */
void mwlSbSetPitch(void *mwsnd, Sint32 notes, Sint32 cents);
/* store in *notes and *cents the two as mwlSbSetPitch last kept them, each
 * within its range */
void mwlSbGetPitch(void *mwsnd, Sint32 *notes, Sint32 *cents);
/* set every channel's direct level, from MW_SB_LVL_MIN to 0 */
void mwlSbSetDrctLvl(void *mwsnd, Sint32 lvl);
/* the direct level mwlSbSetDrctLvl was last given */
Sint32 mwlSbGetDrctLvl(void *mwsnd);
/* set the extra value of kind, one of the MW_SB_EX_PRM_ constants, from a
 * and b. another kind sets nothing */
void mwSbSetExPrm(void *mwsnd, Sint32 kind, Sint32 a, Sint32 b);
/* store the extra value of kind in *a and *b. for MW_SB_EX_PRM_DRCT_LVL,
 * store the direct level in *a and 0 in *b. for an unknown kind, store 0 in
 * both */
void mwSbGetExPrm(void *mwsnd, Sint32 kind, Sint32 *a, Sint32 *b);
/* start the transfer of nsmpl samples at src into channel ch's ring, ofs
 * samples from its start */
void mwlSbTrnsDat(struct mw_sb *sb, Sint32 ch, Sint32 ofs, void *src,
                  Sint32 nsmpl);
/* start the transfer of MW_SB_EX_SIZE bytes at src through the channel's
 * ex_blk. they go to channel ch's ring, ofs samples from its start */
void mwlSbTrnsEx(struct mw_sb *sb, Sint32 ch, Sint32 ofs, void *src);
/* start the transfer of nsmpl samples at src into channel ch's ring, ofs
 * samples from its start. at an ofs of 0 it also copies src's first
 * MW_SB_EX_SIZE bytes just past the ring's end. src must hold that many
 * bytes, even where nsmpl covers fewer */
void mwSbTrns(void *mwsnd, Sint32 ch, Sint32 ofs, void *src, Sint32 nsmpl);
/* run the sound library's block server once, with every interrupt masked.
 * then return where mwSbTrns's last transfer to channel ch's ring stands,
 * as an SDE_MEMBLK_STAT. the transfer past the ring's end isn't counted */
Sint32 mwSbGetTrnsStat(void *mwsnd, Sint32 ch);
/* copy nsmpl samples to dst from channel ch's ring, ofs samples from its
 * start */
void mwlSbCopySndToWrk(struct mw_sb *sb, Sint32 ch, void *dst, Sint32 ofs,
                       Sint32 nsmpl);
/* rotate channel ch's ring by rest samples. rest is what nsmpl leaves over
 * past its whole blocks. the ring's first rest samples go to its end, and
 * every other sample moves down by rest. a rest of 0 moves nothing. nothing
 * calls it */
/* @bug the second scratch buffer starts one block's samples into
 * mwg_sb_pbuf, counted as bytes. at 16 bits it overlaps the first, which
 * loses its samples past the 64th. at 4 bits it lies past the array's end */
void mwlSbAlign256(struct mw_sb *sb, Sint32 ch, Sint32 nsmpl);
/* store in *num the rounds mwlSbReplaceDat makes for a shift of nblock
 * blocks. that is the largest power of two that divides nblock, up to twice
 * MW_SB_BLOCK_NUM. an nblock of 0 gives 0. it uses nothing of nsmpl */
void mwlSbCalcNumTrans(Sint32 nsmpl, Sint32 nblock, Sint32 *num);
/* rotate channel ch's ring by shift blocks. the first shift blocks go to
 * the ring's end, and every other block moves down by shift. the call
 * makes num rounds, one for each cycle of the rotation. a round moves
 * MW_SB_BLOCK_NUM / num blocks, each into the place of the block it moves
 * next. num is mwlSbCalcNumTrans's for shift */
void mwlSbReplaceDat(struct mw_sb *sb, Sint32 ch, Sint32 shift, Sint32 num);
/* rotate every channel's ring so that it starts at the first block boundary
 * at or after sample nsmpl. *adjusted gets the boundary's position before
 * the move. it returns the samples from nsmpl to the boundary. the sound
 * library's blocks are in SDE_MEMBLK_TRANSFER_MODE_CPU while the call runs */
Sint32 mwSbAdjstBufPause(void *mwsnd, Sint32 nsmpl, Sint32 *adjusted);
/* rotate every channel's ring by the whole blocks in nsmpl samples, and
 * return how many samples those blocks hold. the sound library's blocks
 * are in SDE_MEMBLK_TRANSFER_MODE_CPU while the call runs. an nsmpl below
 * one block moves nothing and returns 0 */
Sint32 mwSbAdjstBufDscrd(void *mwsnd, Sint32 nsmpl);
/* the address of mwg_sblib_vtbl */
struct mw_sblib_vtbl *mwSndGetLibHn(void);

#endif
