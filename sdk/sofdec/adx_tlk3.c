/* checks for an ADX header or end record at the front of data.
 * ADXT_InsertSilence puts blocks of silence on a player's input */
#include <sg_xpt.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

#define ADX_SWAP16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))

Sint32 ADXT_CheckHeader(Sint8 *data, Sint32 len, Sint32 *hdlen)
{
    Sint16 offset;
    Sint8 enc;
    Sint8 bps;
    Sint8 blklen;
    Sint8 nch;
    Sint32 sfreq;
    Sint32 total;
    Sint32 blksmpl;
    Uint16 mark;
    Sint32 ret;

    if (len < 2) {
        return 0;
    }
    mark = ADX_SWAP16(*(Uint16 *)data);
    if (mark != ADX_MARK) {
        return 0;
    }
    ret = ADX_DecodeInfo(data, len, &offset, &enc, &bps, &blklen, &nch, &sfreq,
                         &total, &blksmpl);
    if (ret < 0) {
        return 0;
    }
    *hdlen = offset;
    return 1;
}

/* check whether the len bytes at data start with ADX_END_MARK. it returns 1
 * if they do, else 0. on 1, *endlen gets len, not the length the end record
 * holds */
Sint32 ADXT_CheckEnd(Sint8 *data, Sint32 len, Sint32 *endlen)
{
    Uint16 mark;

    if (len < 2) {
        return 0;
    }
    mark = ADX_SWAP16(*(Uint16 *)data);
    if (mark != ADX_END_MARK) {
        return 0;
    }
    *endlen = len;
    return 1;
}

/* put samples / ADXT_BLK_SMPL zeroed blocks of each channel on the input joint.
 * it puts fewer when the joint's free line holds fewer. that line may wrap at
 * the ring's end, so the blocks go in two chunks. it returns the samples put in
 * each channel, or 0 with no input joint */
Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 samples)
{
    SJ sj;
    SJCK ck;
    SJCK rest;
    Sint32 blocks;
    Sint32 block;
    Sint32 bytes;
    Sint32 len;
    Sint32 written;

    sj = adxt->sji;
    if (sj == NULL) {
        return 0;
    }
    blocks = samples / ADXT_BLK_SMPL;
    block = nch * ADXT_BLK_LEN;
    bytes = blocks * block;
    written = 0;

    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, bytes, &ck);
    len = ck.len / block * block;
    memset(ck.data, 0, len);
    SJ_SplitChunk(&ck, len, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
    bytes = bytes - len;
    written += len;

    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, bytes, &ck);
    len = ck.len / block * block;
    memset(ck.data, 0, len);
    SJ_SplitChunk(&ck, len, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
    written += len;

    return written / block * ADXT_BLK_SMPL;
}
