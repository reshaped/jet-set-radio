/* ADX header readers, and the coefficients of the filter that predicts each
 * sample from the two before it */
#include <math.h>
#include <sg_xpt.h>
#include <sofdec.h>

/* an ADX header starts with ADX_MARK, then the data's offset counted from
 * ADX_DTOFS_BASE, the end of those two halfwords. the record that ends a
 * stream's data starts with ADX_END_MARK, then the count of its bytes after
 * ADX_DTOFS_BASE. every field is big-endian */
#define ADX_DTOFS_BASE 4
/* ADX_MARK as a little-endian read of the halfword gives it */
#define ADX_MARK_LE 0x80
/* the header each reader needs, in bytes. ADX_DecodeInfo's ends with total,
 * and ADX_DecodeInfoExADPCM2's with cof. ADX_DecodeInfoExLoop's holds four
 * bytes more after end_ofst, the loop's last field. the last two readers also
 * refuse a data offset under that length */
#define ADX_HDR_INFO_LEN 16
#define ADX_HDR_COF_LEN 18
#define ADX_HDR_LOOP_LEN 48
/* the value of found until ADX_FindHeader finds a mark: past any offset */
#define ADX_NOT_FOUND 0x7fffffff

typedef struct {
    Uint16 mark;
    Sint16 dtofs;
    Sint8 enc;
    Sint8 blklen;
    Sint8 bps;
    Sint8 nch;
    Sint32 sfreq;
    Sint32 total;
    Uint16 cof;
    Sint8 ver;
    Sint8 rev;
    Sint16 ins_nsmpl;
    Sint16 nloop;
    Sint16 reserved;
    Sint16 type;
    Sint32 start_pos;
    Sint32 start_ofst;
    Sint32 end_pos;
    Sint32 end_ofst;
} ADX_HDR;
#define HDR(hdr) ((const ADX_HDR *)(hdr))

#define ADX_SWAP16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))
#define ADX_SWAP32(x)                                                          \
    ((Uint8)((x) >> 24) | (((x) >> 8) & 0xff00) | (((x) << 8) & 0xff0000) |    \
     ((x) << 24))

#define TWO_PI 6.283185307
/* k0 and k1 count 1/COEF_ONE units, as sofdec.h says. k0 is 2c, and k1 is
 * -c * c */
#define COEF_ONE 4096.0
#define COEF_TWO 8192.0

void ADX_GetCoefficient(Sint32 cutoff, Sint32 sfreq, Sint16 *k0, Sint16 *k1)
{
    Float a;
    Float b;
    Float c;

    a = sqrt(2.0) - cos(TWO_PI * cutoff / sfreq);
    b = sqrt(2.0) - 1.0;
    c = (a - sqrt((a + b) * (a - b))) / b;
    *k0 = (Sint16)(c * COEF_TWO);
    *k1 = (Sint16)(-(c * c * COEF_ONE));
}

/* find ADX_MARK in the len bytes at data, which must be at an even address.
 * only a halfword at an even offset is tried. *offset gets the first mark's
 * offset, and it returns 0. without a mark *offset gets 0, and it returns -1.
 * nothing past the mark is checked */
Sint32 ADX_FindHeader(const Sint8 *data, Sint32 len, Sint16 *offset)
{
    register Sint32 pos;
    Sint32 found = ADX_NOT_FOUND;
    Sint32 mark;

    for (pos = 0; pos < len - 1; pos += 2) {
        mark = *(const Sint16 *)(data + pos);
        if (mark == ADX_MARK_LE) {
            if (pos < found) {
                found = pos;
            }
            break;
        }
    }
    if (found != ADX_NOT_FOUND) {
        *offset = found;
        return 0;
    } else {
        *offset = 0;
        return -1;
    }
}

Sint32 ADX_DecodeInfo(const Sint8 *hdr, Sint32 hdrsize, Sint16 *dtofs,
                      Sint8 *enc, Sint8 *bps, Sint8 *blklen, Sint8 *nch,
                      Sint32 *sfreq, Sint32 *total, Sint32 *blksmpl)
{
    const Sint8 *data = hdr;
    Uint16 mark;
    Sint32 pos;

    if (hdrsize < ADX_HDR_INFO_LEN) {
        return -1;
    }
    mark = ADX_SWAP16(HDR(hdr)->mark);
    if (mark != ADX_MARK) {
        return -2;
    }
    *dtofs = ADX_SWAP16(HDR(data)->dtofs) + ADX_DTOFS_BASE;
    pos = ADX_DTOFS_BASE;
    *enc = data[pos++];
    *blklen = data[pos++];
    *bps = data[pos++];
    *nch = data[pos++];
    *sfreq = ADX_SWAP32(*(const Sint32 *)(data + pos));
    pos += 4;
    *total = ADX_SWAP32(*(const Sint32 *)(data + pos));
    /* a block is a 2-byte scale, then its samples */
    *blksmpl = (*blklen - 2) * 8 / *bps;
    return 0;
}

Sint32 ADX_DecodeInfoExADPCM2(const Sint8 *hdr, Sint32 hdrsize, Sint16 *cof)
{
    Sint32 dtofs;
    Uint16 mark;

    if (hdrsize < ADX_HDR_COF_LEN) {
        return -1;
    }
    mark = ADX_SWAP16(HDR(hdr)->mark);
    if (mark != ADX_MARK) {
        return -2;
    }
    dtofs = ADX_SWAP16(HDR(hdr)->dtofs);
    if (dtofs < ADX_HDR_COF_LEN - ADX_DTOFS_BASE) {
        return -1;
    }
    *cof = ADX_SWAP16(HDR(hdr)->cof);
    return 0;
}

Sint32 ADX_DecodeInfoExLoop(const Sint8 *hdr, Sint32 hdrsize, Sint32 *ins_nsmpl,
                            Sint16 *nloop, Sint16 *type, Sint32 *start_pos,
                            Sint32 *start_ofst, Sint32 *end_pos,
                            Sint32 *end_ofst)
{
    Sint32 len;
    Uint16 mark;

    *nloop = 0;
    len = ADX_HDR_LOOP_LEN;
    if (hdrsize < len) {
        return -1;
    }
    mark = ADX_SWAP16(HDR(hdr)->mark);
    if (mark != ADX_MARK) {
        return -2;
    }
    len = ADX_SWAP16(HDR(hdr)->dtofs);
    if (len < ADX_HDR_LOOP_LEN - ADX_DTOFS_BASE) {
        return -1;
    }
    *ins_nsmpl = ADX_SWAP16(HDR(hdr)->ins_nsmpl);
    *nloop = ADX_SWAP16(HDR(hdr)->nloop);
    if (*nloop != 1) {
        return -2;
    }
    *type = ADX_SWAP16(HDR(hdr)->type);
    *start_pos = ADX_SWAP32(HDR(hdr)->start_pos);
    *start_ofst = ADX_SWAP32(HDR(hdr)->start_ofst);
    *end_pos = ADX_SWAP32(HDR(hdr)->end_pos);
    *end_ofst = ADX_SWAP32(HDR(hdr)->end_ofst);
    return 0;
}

/* read the record that ends a stream's data, at data. *offset gets the bytes
 * from data to the record's end, and it returns 0. it returns -1 for a len
 * under ADX_HDR_INFO_LEN, though it reads four bytes. it returns -2 for any
 * mark but ADX_END_MARK. a failure leaves *offset as it was */
Sint32 ADX_DecodeEnd(const Sint8 *data, Sint32 len, Sint16 *offset)
{
    Uint16 mark;
    const Sint8 *hdr = data;

    if (len < ADX_HDR_INFO_LEN) {
        return -1;
    }
    mark = ADX_SWAP16(HDR(data)->mark);
    if (mark != ADX_END_MARK) {
        return -2;
    }
    *offset = ADX_SWAP16(HDR(hdr)->dtofs) + ADX_DTOFS_BASE;
    return 0;
}
