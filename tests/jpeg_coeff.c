#include <assert.h>
#include <string.h>
#include "system/jpeg_codec.h"

/* zigzag position 3 lands at row 2 and column 0, index 16 of the block's
 * 8-wide rows */
#define AC_INDEX 16

/* the next block of component must hold dc, then ac at AC_INDEX and 0
 * elsewhere. its read must end at end_bit with the predictor at dc */
static void check_block(JpegDecoder *decoder, int component, int dc, int ac,
                        unsigned end_bit)
{
    short block[JPEG_COEFFICIENTS];
    int i;

    memset(block, 0xff, sizeof(block));
    assert(jpeg_read_coefficients(decoder, block, component) == 0);
    assert(decoder->bit_position == end_bit && decoder->dc[component] == dc);
    assert(block[0] == dc);
    for (i = 1; i < JPEG_COEFFICIENTS; ++i) {
        assert(block[i] == (i == AC_INDEX ? ac : 0));
    }
}

int main(void)
{
    /* the scan holds four blocks. the first, a luma block, raises the DC by
     * 3 and puts 1 at AC_INDEX after two zeros. the other three change only
     * the DC: -3 for luma, -1 for Cb and +1 for Cr. the zero bytes after them
     * feed the 16 bits each Huffman read takes */
    unsigned char scan[16] = {0x7f, 0x34, 0xca, 0x43, 0x00};
    JpegDecoder decoder = {0};
    short block[JPEG_COEFFICIENTS];

    memcpy(jpeg_read_luma_dc, jpeg_luma_dc, sizeof(jpeg_luma_dc));
    memcpy(jpeg_read_chroma_dc, jpeg_chroma_dc, sizeof(jpeg_chroma_dc));
    memcpy(jpeg_read_luma_ac, jpeg_luma_ac, sizeof(jpeg_luma_ac));
    memcpy(jpeg_read_chroma_ac, jpeg_chroma_ac, sizeof(jpeg_chroma_ac));
    decoder.options.work = scan;
    decoder.options.size = sizeof(scan);
    decoder.dc[JPEG_Y] = 7;
    decoder.dc[JPEG_CB] = -10;
    decoder.dc[JPEG_CR] = 21;
    check_block(&decoder, JPEG_Y, 10, 1, 15);
    check_block(&decoder, JPEG_Y, 7, 0, 24);
    check_block(&decoder, JPEG_CB, -11, 0, 29);
    check_block(&decoder, JPEG_CR, 22, 0, 34);
    assert(decoder.dc[JPEG_Y] == 7 && decoder.dc[JPEG_CB] == -11);

    /* a read through an emptied table matches no code and fails */
    memset(jpeg_read_luma_ac, 0, sizeof(jpeg_read_luma_ac));
    decoder.bit_position = 0;
    assert(jpeg_read_coefficients(&decoder, block, JPEG_Y) == -1);
    memset(jpeg_read_luma_dc, 0, sizeof(jpeg_read_luma_dc));
    decoder.bit_position = 0;
    assert(jpeg_read_coefficients(&decoder, block, JPEG_Y) == -1);
    return 0;
}
