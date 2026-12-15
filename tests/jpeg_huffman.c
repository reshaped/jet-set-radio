#include <assert.h>
#include <string.h>
#include "system/jpeg_codec.h"

int jpeg_write_huffman(JpegEncoder *encoder);

/* a DHT segment's symbols start 21 bytes in. before them come its marker
 * and length, its table id and 16 code counts. the length leaves out the
 * 2-byte marker, so it is the symbol count + 19 */
#define SYMBOLS_OFFSET 21

/* collect appends each write to bytes. bytes fits the four segments, 33
 * bytes for each DC table and 183 for each AC. the write numbered fail_at
 * fails, and 0 fails none */
typedef struct {
    unsigned char bytes[432];
    int size, calls, fail_at;
} Output;

static int collect(void *data, int size, void *context)
{
    Output *out = context;
    if (++out->calls == out->fail_at) {
        return -out->calls;
    }
    assert(size > 0 && out->size + size <= (int)sizeof(out->bytes));
    memcpy(out->bytes + out->size, data, size);
    out->size += size;
    return size;
}

/* check the DHT segment at p, which lists count symbols for table id. each
 * symbol appears once, and table holds the canonical code its length gives.
 * return the end of the segment */
static const unsigned char *check_table(const unsigned char *p, int id,
                                        const HuffmanCode (*table)[16],
                                        int count)
{
    unsigned char seen[256] = {0};
    const unsigned char *symbols = p + SYMBOLS_OFFSET;
    unsigned code = 0;
    int length, i;
    assert(p[0] == 0xff && p[1] == 0xc4);
    assert(p[2] == 0 && p[3] == count + 19 && p[4] == id);
    for (length = 1; length <= JPEG_CODE_BITS; ++length) {
        code <<= 1;
        for (i = 0; i < p[4 + length]; ++i) {
            int symbol;
            assert(symbols < p + SYMBOLS_OFFSET + count);
            symbol = *symbols++;
            assert(id >= 0x10 || symbol < 16);
            assert(!seen[symbol]);
            seen[symbol] = 1;
            assert(table[symbol >> 4][symbol & 15].length == length);
            assert(table[symbol >> 4][symbol & 15].code == code);
            ++code;
        }
    }
    assert(symbols == p + SYMBOLS_OFFSET + count);
    return symbols;
}

static void check_reader(Output *out)
{
    JpegDecoder decoder = {0};
    unsigned char combined[sizeof(out->bytes)];
    /* a segment of length 3 whose one byte, table id 2, names no table */
    unsigned char invalid[] = {0, 3, 2};
    unsigned char *p = out->bytes;
    int i, total = 2;

    /* a metadata read skips the segment without installing it, so the
     * length of 99 survives */
    jpeg_read_luma_dc[0].length = 99;
    decoder.info_only = 1;
    decoder.cursor = p + 2;
    assert(jpeg_read_dht(&decoder) == 0);
    assert(decoder.cursor == p + 2 + p[3] && jpeg_read_luma_dc[0].length == 99);

    decoder.info_only = 0;
    for (i = 0; i < 4; ++i) {
        int size = p[2] * 256 + p[3];
        decoder.cursor = p + 2;
        assert(jpeg_read_dht(&decoder) == 0);
        assert(decoder.cursor == p + size + 2);
        memcpy(combined + total, p + 4, size - 2);
        total += size - 2;
        p = decoder.cursor;
    }
    assert(p == out->bytes + out->size);
    assert(!memcmp(jpeg_read_luma_dc, jpeg_luma_dc, sizeof(jpeg_luma_dc)));
    assert(
        !memcmp(jpeg_read_chroma_dc, jpeg_chroma_dc, sizeof(jpeg_chroma_dc)));
    assert(!memcmp(jpeg_read_luma_ac, jpeg_luma_ac, sizeof(jpeg_luma_ac)));
    assert(
        !memcmp(jpeg_read_chroma_ac, jpeg_chroma_ac, sizeof(jpeg_chroma_ac)));

    /* a single segment can hold all four tables. reading it clears each
     * entry whose symbol its table doesn't list */
    combined[0] = total >> 8;
    combined[1] = total & 255;
    decoder.cursor = combined;
    memset(jpeg_read_chroma_ac, 0xff, sizeof(jpeg_read_chroma_ac));
    assert(jpeg_read_dht(&decoder) == 0 && decoder.cursor == combined + total);
    assert(
        !memcmp(jpeg_read_chroma_ac, jpeg_chroma_ac, sizeof(jpeg_chroma_ac)));

    decoder.cursor = invalid;
    assert(jpeg_read_dht(&decoder) == -1);
}

int main(void)
{
    JpegEncoder encoder = {0};
    Output out = {{0}, 0, 0, 0};
    const unsigned char *p;
    int fail_at;

    encoder.options.input.write = collect;
    encoder.options.input.context = &out;
    /* each table takes three writes: its marker and length, its id and
     * counts, then its symbols */
    assert(jpeg_write_huffman(&encoder) == 0);
    assert(out.size == sizeof(out.bytes) && out.calls == 12);
    p = check_table(out.bytes, 0x00, &jpeg_luma_dc, 12);
    p = check_table(p, 0x01, &jpeg_chroma_dc, 12);
    p = check_table(p, 0x10, jpeg_luma_ac, 162);
    p = check_table(p, 0x11, jpeg_chroma_ac, 162);
    assert(p == out.bytes + out.size);

    check_reader(&out);

    for (fail_at = 1; fail_at <= 12; ++fail_at) {
        out.calls = out.size = 0;
        out.fail_at = fail_at;
        assert(jpeg_write_huffman(&encoder) == -fail_at);
        assert(out.calls == fail_at);
    }
    return 0;
}
