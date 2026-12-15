/* the JPEG codec's shared internals. each of its sources with code opens with
 * #pragma optimization_level 0: CodeWarrior compiles the codec unoptimized */
#ifndef JGR_JPEG_CODEC_H
#define JGR_JPEG_CODEC_H

#include "system/jpeg.h"

/* the codecs' named errors, with the values of COM's E_INVALIDARG, E_NOTIMPL
 * and E_ABORT. other failures return -1. any negative result stops a codec, a
 * callback's included */
#define JPEG_INVALID_ARGUMENT ((int)0x80070057)
#define JPEG_UNSUPPORTED ((int)0x80004001)
#define JPEG_NO_WORKSPACE ((int)0x80004004)

/* JPEG_MIN_WORK is the smallest workspace a codec takes. each codec's size
 * leaves out the workspace's last JPEG_WORK_MARGIN bytes. the encoder can
 * stuff a byte there, past its flush point. the decoder fails once it reads
 * more than JPEG_SEARCH_LIMIT bytes seeking a marker or skipping a segment */
enum { JPEG_MIN_WORK = 256, JPEG_WORK_MARGIN = 16, JPEG_SEARCH_LIMIT = 100000 };
/* the largest workspace the port takes, 256 MiB */
#define JPEG_MAX_WORK 0x10000000U
/* a refill moves the workspace's last JPEG_REWIND_BYTES to its start. a
 * Huffman read can still rewind into them. reading resumes after them, at bit
 * JPEG_REWIND_BITS */
#define JPEG_REWIND_BYTES 4
#define JPEG_REWIND_BITS 32

enum { JPEG_Y, JPEG_CB, JPEG_CR, JPEG_CHANNELS };
/* a block holds JPEG_COEFFICIENTS coefficients. each pass of either transform
 * adds JPEG_DCT_ROUND to its sums, then shifts them right by JPEG_DCT_SHIFT.
 * jpeg_blocks gives each channel four blocks from its JPEG_*_BASE, a 2 by 2
 * grid in row order */
enum {
    JPEG_COEFFICIENTS = 64,
    JPEG_DCT_SHIFT = 8,
    JPEG_DCT_ROUND = 1 << (JPEG_DCT_SHIFT - 1),
    JPEG_BLOCKS_PER_CHANNEL = 4,
    JPEG_Y_BASE = 0,
    JPEG_CB_BASE = 4,
    JPEG_CR_BASE = 8,
    JPEG_BLOCK_COUNT = JPEG_CHANNELS * JPEG_BLOCKS_PER_CHANNEL
};
/* a block is JPEG_BLOCK_SIDE coefficients on a side. a tile is one or two
 * blocks on a side, so JPEG_TILE_SIDE pixels at most */
#define JPEG_BLOCK_SIDE 8
#define JPEG_TILE_SIDE 16
/* the level shift. the encoder takes it from each luma sample before the
 * forward transform. the decoder adds it back after the inverse */
#define JPEG_LEVEL_SHIFT 128

/* a marker is JPEG_PREFIX, then its code byte. JpegMarker holds the two as a
 * big-endian word */
#define JPEG_PREFIX 0xff
enum JpegMarker {
    JPEG_TEM = 0xff01,
    JPEG_SOF0 = 0xffc0,
    JPEG_SOF1,
    JPEG_SOF2,
    JPEG_SOF3,
    JPEG_DHT,
    JPEG_SOF5,
    JPEG_SOF6,
    JPEG_SOF7,
    JPEG_SOF9 = 0xffc9,
    JPEG_SOF10,
    JPEG_SOF11,
    JPEG_DAC,
    JPEG_SOF13,
    JPEG_SOF14,
    JPEG_SOF15,
    JPEG_SOI = 0xffd8,
    JPEG_EOI = 0xffd9,
    JPEG_SOS = 0xffda,
    JPEG_DQT = 0xffdb,
    JPEG_DRI = 0xffdd,
    JPEG_COM = 0xfffe
};

/* a segment opens with its marker, then a big-endian length word. the length
 * counts its own two bytes and those after them, but not the marker */
#define JPEG_MARKER_BYTES 2
#define JPEG_LENGTH_BYTES 2
#define JPEG_SEGMENT_HEADER 4

/* the three components' IDs in SOF and SOS */
enum { JPEG_ID_Y = 1, JPEG_ID_CB, JPEG_ID_CR };
/* SOF's and SOS's lengths for three components, the length word included */
enum { JPEG_SOF_SIZE = 17, JPEG_SOS_SIZE = 12 };
/* SOF's JPEG_SOF_FRAME bytes hold the sample precision, JPEG_PRECISION bits,
 * then the height and width. its JPEG_SOF_COMPONENTS bytes hold the component
 * count, then each component's ID, sampling and quantizer */
#define JPEG_PRECISION 8
#define JPEG_SOF_FRAME 5
#define JPEG_SOF_COMPONENTS 10
/* SOS's JPEG_SOS_COMPONENTS bytes hold the component count, then each
 * component's ID and tables. its JPEG_SOS_SELECTION bytes then hold the
 * spectral selection's start and end and the successive approximation. a
 * baseline scan selects coefficients JPEG_SPECTRAL_START to the block's last,
 * with an approximation of JPEG_APPROXIMATION */
#define JPEG_SOS_COMPONENTS 7
#define JPEG_SOS_SELECTION 3
#define JPEG_SPECTRAL_START 0
#define JPEG_APPROXIMATION 0
/* DRI's length: its length word and a two-byte restart interval */
#define JPEG_DRI_SIZE 4
/* a component's sampling factors in SOF: horizontal in the high nibble, and
 * vertical in the low */
enum {
    JPEG_GRID_2X2 = 0x22,
    JPEG_GRID_2X1 = 0x21,
    JPEG_GRID_1X2 = 0x12,
    JPEG_GRID_1X1 = 0x11
};
/* DQT's table numbers, and a table's bytes in DQT, its number's included */
enum {
    JPEG_QUANT_Y = 0,
    JPEG_QUANT_CHROMA = 1,
    JPEG_DQT_BYTES = 1 + JPEG_COEFFICIENTS
};
/* DQT names a table in a byte. the high nibble holds its precision, 0 for
 * one-byte quantizers. the low nibble holds its number */
#define JPEG_DQT_PRECISION 0xf0
#define JPEG_DQT_NUMBER 0xf

/* DHT names a table in a byte. the high nibble holds its class, 0 for DC and 1
 * for AC. the low nibble holds its number */
enum {
    JPEG_DHT_Y_DC = 0x00,
    JPEG_DHT_CHROMA_DC = 0x01,
    JPEG_DHT_Y_AC = 0x10,
    JPEG_DHT_CHROMA_AC = 0x11
};
/* SOS gives each component a byte of table numbers. the high nibble names its
 * DC table, and the low its AC table */
enum { JPEG_SCAN_Y = 0x00, JPEG_SCAN_CHROMA = 0x11 };
/* JPEG_CODE_BITS is the longest Huffman code, in bits. a DHT table opens with
 * JPEG_DHT_HEADER bytes: its class and number, then a code count per length.
 * an AC symbol holds a run of zeros in its high nibble, at most JPEG_MAX_RUN.
 * its low nibble holds the value's category. a table's HuffmanCodes take
 * JPEG_DC_WORDS or JPEG_AC_WORDS shorts */
enum {
    JPEG_CODE_BITS = 16,
    JPEG_DHT_HEADER = 1 + JPEG_CODE_BITS,
    JPEG_DC_SYMBOLS = 16,
    JPEG_AC_SYMBOLS = 256,
    JPEG_MAX_RUN = 15,
    JPEG_DC_WORDS = JPEG_DC_SYMBOLS * 2,
    JPEG_AC_WORDS = JPEG_AC_SYMBOLS * 2
};
/* the encoder's AC tables, by run and by category */
#define JPEG_AC_RUNS 16
#define JPEG_AC_CATEGORIES 16

typedef struct {
    JpegWrite input;
    void *work;
    unsigned size;
} EncodeOptions;

typedef struct {
    JpegRead input;
    void *work;
    unsigned size;
} DecodeOptions;

typedef struct JpegDecoderTable JpegDecoderTable;
typedef struct JpegEncoderTable JpegEncoderTable;

typedef struct JpegDecoder {
    DecodeOptions options;
    unsigned width, height, y_sampling;
    unsigned cb_sampling, cr_sampling;
    unsigned block_width, block_height;
    unsigned bit_position, bytes_read;
    short dc[JPEG_CHANNELS];
    unsigned char *cursor;
    unsigned restart_interval, interval_count;
    int info_only;
    const JpegDecoderTable *vtable;
} JpegDecoder;

typedef struct JpegEncoder {
    EncodeOptions options;
    unsigned block_width, block_height;
    unsigned bit_count;
    short dc[JPEG_CHANNELS];
    const JpegEncoderTable *vtable;
} JpegEncoder;

/* the two codecs, and the workspace jpeg_set_work registers for both.
 * jpeg_work is null, and jpeg_work_size 0, while none is registered */
extern JpegEncoder jpeg_encoder;
extern JpegDecoder jpeg_decoder;
extern unsigned jpeg_work_size;
extern void *jpeg_work;

/* a tile in its three forms, which both codecs share. jpeg_pixels packs it at
 * a stride of the tile's width. jpeg_planes holds each channel's sample of
 * each pixel at a stride of JPEG_TILE_SIDE. jpeg_blocks holds its
 * coefficients */
extern unsigned jpeg_pixels[JPEG_TILE_SIDE * JPEG_TILE_SIDE];
extern short jpeg_planes[JPEG_CHANNELS][JPEG_TILE_SIDE][JPEG_TILE_SIDE];
extern short jpeg_blocks[JPEG_BLOCK_COUNT][JPEG_COEFFICIENTS];

extern int jpeg_dct[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE];
/* the row-major coefficient index of each scan position */
extern unsigned char jpeg_zigzag[JPEG_COEFFICIENTS];

/* the encoder's tables, as jpeg.c sets them until jpeg_write_image replaces
 * one. jpeg_comment is the text of the COM segment the encoder writes */
extern char jpeg_comment[];
extern unsigned char jpeg_luma_quant[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE],
    jpeg_chroma_quant[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE];
extern HuffmanCode jpeg_luma_dc[JPEG_DC_SYMBOLS],
    jpeg_chroma_dc[JPEG_DC_SYMBOLS];
extern HuffmanCode jpeg_luma_ac[JPEG_AC_RUNS][JPEG_AC_CATEGORIES],
    jpeg_chroma_ac[JPEG_AC_RUNS][JPEG_AC_CATEGORIES];

/* the decoder's tables, as the latest DQT and DHT segments left them, which
 * jpeg_decoder_get_tables copies out */
extern unsigned char jpeg_read_luma_quant[JPEG_COEFFICIENTS],
    jpeg_read_chroma_quant[JPEG_COEFFICIENTS];
extern HuffmanCode jpeg_read_luma_dc[JPEG_DC_SYMBOLS],
    jpeg_read_chroma_dc[JPEG_DC_SYMBOLS];
extern HuffmanCode jpeg_read_luma_ac[JPEG_AC_SYMBOLS],
    jpeg_read_chroma_ac[JPEG_AC_SYMBOLS];

/* jpeg_copy_words copies short_count shorts from src to dest, and
 * jpeg_copy_bytes byte_count bytes. neither reads codec. a count must be
 * nonzero: the original copies 2^32 items for 0 */
void jpeg_copy_words(void *codec, short *dest, const short *src,
                     unsigned short_count);
void jpeg_copy_bytes(void *codec, unsigned char *dest, const unsigned char *src,
                     unsigned byte_count);

/* jpeg_read_image's steps, in call order. jpeg_decoder_init copies options
 * and points the cursor at the stream. jpeg_decode returns once it has
 * decoded the stream's first scan */
int jpeg_decoder_init(JpegDecoder *decoder, DecodeOptions *options);
int jpeg_read_soi(JpegDecoder *decoder);
int jpeg_decode(JpegDecoder *decoder);
int jpeg_decoder_get_tables(JpegDecoder *decoder);

/* jpeg_byte reads the byte at the cursor, and jpeg_word the big-endian word
 * there. each moves the cursor past what it reads */
unsigned char jpeg_byte(JpegDecoder *decoder);
unsigned short jpeg_word(JpegDecoder *decoder);

/* the segment readers. each expects the cursor at its segment's length word,
 * past the marker */
int jpeg_skip_segment(JpegDecoder *decoder);
int jpeg_skip_marker(JpegDecoder *decoder);
int jpeg_read_dri(JpegDecoder *decoder);
int jpeg_read_dqt(JpegDecoder *decoder);
int jpeg_read_dht(JpegDecoder *decoder);
int jpeg_read_sof(JpegDecoder *decoder);
int jpeg_read_sos(JpegDecoder *decoder);

/* zero the DC predictors, and fill the workspace with the scan's first
 * bytes */
int jpeg_begin_scan(JpegDecoder *decoder);
int jpeg_end_scan(JpegDecoder *decoder);
/* decode the next block of component's channel into block, in row-major
 * order */
int jpeg_read_coefficients(JpegDecoder *decoder, short *block, int component);
/* jpeg_read_dc decodes the next DC difference with table. jpeg_read_ac
 * decodes the next AC value, and the run of zeros before it */
int jpeg_read_dc(JpegDecoder *decoder, short *value, HuffmanCode *table);
int jpeg_read_ac(JpegDecoder *decoder, short *value, HuffmanCode *table,
                 int *zeros);
/* read count bits, at most 16, into *value, the first the most significant */
int jpeg_read_bits(JpegDecoder *decoder, short *value, short count);
/* refill the workspace from the scan's data. 0xff 0x00 becomes 0xff, other
 * markers drop out, and EOI ends the fill */
int jpeg_refill(JpegDecoder *decoder);

/* the decoder's steps from a tile's blocks to jpeg_pixels, in call order.
 * jpeg_inverse_block is jpeg_inverse_dct's transform of one block */
void jpeg_dequantize(JpegDecoder *decoder);
void jpeg_inverse_dct(JpegDecoder *decoder);
void jpeg_inverse_block(short block[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE]);
void jpeg_upsample(JpegDecoder *decoder);
void jpeg_to_rgb(JpegDecoder *decoder, unsigned width, unsigned height);

/* jpeg_write_image's steps, in call order. jpeg_encoder_write_header installs
 * the caller's tables, then writes every segment before the scan's data */
int jpeg_encoder_init(JpegEncoder *encoder, EncodeOptions *options);
int jpeg_encoder_write_header(JpegEncoder *encoder);
int jpeg_encode(JpegEncoder *encoder);
int jpeg_encoder_write_end(JpegEncoder *encoder);

/* jpeg_write_data hands size bytes at data to the write callback, or returns
 * 1 without one. jpeg_marker returns a static two-byte buffer, which its next
 * call overwrites */
int jpeg_write_data(JpegEncoder *encoder, void *data, int size);
int jpeg_start_marker(JpegEncoder *encoder);
int jpeg_write_comment(JpegEncoder *encoder);
int jpeg_write_quant(JpegEncoder *encoder);
int jpeg_write_huffman(JpegEncoder *encoder);
unsigned char *jpeg_marker(JpegEncoder *encoder, int marker);
unsigned char *jpeg_store_word(JpegEncoder *encoder, unsigned char *bytes,
                               int word);
/* fill counts[0..15] with how many of table's symbol_count codes have each
 * length from 1 to 16. fill symbols with those codes' indexes, by length and
 * then by index. it returns how many symbols it fills */
int jpeg_huffman_entries(HuffmanCode *table, unsigned char *counts,
                         unsigned char *symbols, int symbol_count);

/* the encoder's steps for a tile, from jpeg_pixels to its coded blocks. mode
 * selects the luma blocks, and each chroma channel takes one block */
void jpeg_rgb_to_ycbcr(JpegEncoder *encoder, unsigned width, unsigned height);
void jpeg_downsample(JpegEncoder *encoder, int mode);
void jpeg_fdct(JpegEncoder *encoder, int mode);
void jpeg_quantize(JpegEncoder *encoder, int mode);
int jpeg_encode_block(JpegEncoder *encoder, short *block, int component);

/* jpeg_magnitude is a value's category, the bits it takes. jpeg_send_dc sends
 * a DC difference, and jpeg_send_ac a value after run zeros. an AC value of 0
 * with a run of 15 stands for 16 zeros. with a run of 0 it ends the block */
short jpeg_magnitude(short coefficient);
int jpeg_send_dc(JpegEncoder *encoder, short value, HuffmanCode *codes);
int jpeg_send_ac(JpegEncoder *encoder, short value, HuffmanCode *codes,
                 int run);
/* send bits' low count bits, the most significant first. a 0 byte follows
 * each whole 0xff byte, as JPEG stuffs a scan's data. the workspace goes to
 * write each time it fills */
int jpeg_send_bits(JpegEncoder *encoder, short bits, short count);

/* each codec's entry points, which its vtable field points at. type and
 * adjustment are 0 in both tables. nothing calls through either: jpeg_api.c
 * calls each step directly */
struct JpegDecoderTable {
    const void *type;
    int adjustment;
    int (*init)(JpegDecoder *, DecodeOptions *);
    int (*read_soi)(JpegDecoder *);
    int (*get_tables)(JpegDecoder *);
    int (*decode)(JpegDecoder *);
};

struct JpegEncoderTable {
    const void *type;
    int adjustment;
    int (*init)(JpegEncoder *, EncodeOptions *);
    int (*write_header)(JpegEncoder *);
    int (*write_end)(JpegEncoder *);
    int (*encode)(JpegEncoder *);
};

/* build jpeg_encoder and jpeg_decoder, and register their destructors.
 * global_constructors (jpeg_tables.c) lists it, but nothing reads that table,
 * so nothing calls it */
void init_jpeg_objects(void);
extern const JpegDecoderTable jpeg_decoder_vtable;
extern const JpegEncoderTable jpeg_encoder_vtable;

#endif
