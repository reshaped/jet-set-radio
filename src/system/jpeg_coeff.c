#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_spill.h"
#include "system/member_offset.h"
#ifndef __MWERKS__
#include <assert.h>
#endif

/* block[jpeg_zigzag[i++]] = coefficient. position and index are JpegSlots
 * (jpeg_spill.h), which carry i's old value and the zigzag index */
#define WRITE_COEFFICIENT(position, index, coefficient)                        \
    JPEG_INT(position) = i;                                                    \
    i = JPEG_INT(position) + 1;                                                \
    JPEG_INT(index) = jpeg_zigzag[JPEG_INT(position)];                         \
    block[JPEG_INT(index)] = (coefficient)

/* decoder->dc[component], reached through slot, a JpegSlot (jpeg_spill.h).
 * slot holds (char *)decoder + component * sizeof(short) */
#define PREDICTOR(slot)                                                        \
    (*(short *)(JPEG_ADDRESS(slot) + MEMBER_OFFSET(JpegDecoder, dc)))

int jpeg_read_coefficients(JpegDecoder *decoder, short *block, int component)
{
    HuffmanCode *dc, *ac;
    JpegSlot dc_status, channel, predictor, predictor_channel, ac_status;
    JpegSlot pad, blank, run, skip, left, next, sample;
    short diff, value;
    int i, zeros, status;

#ifndef __MWERKS__
    /* jpeg_decode passes only JPEG_Y, JPEG_CB and JPEG_CR */
    assert(component >= 0 && component < JPEG_CHANNELS);
#endif
    switch (component) {
    case JPEG_Y:
        dc = jpeg_read_luma_dc;
        ac = jpeg_read_luma_ac;
        break;
    case JPEG_CB:
    case JPEG_CR:
        dc = jpeg_read_chroma_dc;
        ac = jpeg_read_chroma_ac;
#ifdef NONMATCHING
        break;
    default:
        return -1;
#endif
    }

    status = 0;
    diff = 0;
    JPEG_INT(dc_status) = jpeg_read_dc(decoder, &diff, dc);
    status = JPEG_INT(dc_status);
    if (JPEG_INT(dc_status) < 0) {
        return status;
    }

    JPEG_INT(channel) = component;
    block[0] = decoder->dc[JPEG_INT(channel)] + diff;
    JPEG_INT(predictor_channel) = component;
    JPEG_ADDRESS(predictor) =
        (char *)decoder + JPEG_INT(predictor_channel) * sizeof(short);
    PREDICTOR(predictor) = PREDICTOR(predictor) + diff;
    i = 1;
    do {
        zeros = 0;
        value = 0;
        JPEG_INT(ac_status) = jpeg_read_ac(decoder, &value, ac, &zeros);
        status = JPEG_INT(ac_status);
        if (JPEG_INT(ac_status) < 0) {
            return status;
        }

        if (zeros == 0 && value == 0) {
            while (i < JPEG_COEFFICIENTS) {
                WRITE_COEFFICIENT(pad, blank, 0);
            }
            break;
        }
        while ((JPEG_INT(left) = zeros, zeros = JPEG_INT(left) - 1,
                JPEG_INT(left) > 0)) {
            if (i >= JPEG_COEFFICIENTS) {
                break;
            }
            WRITE_COEFFICIENT(run, skip, 0);
        }
#ifdef NONMATCHING
        if (i >= JPEG_COEFFICIENTS) {
            return -1;
        }
#endif
        WRITE_COEFFICIENT(next, sample, value);
    } while (i < JPEG_COEFFICIENTS);
    return 0;
}
