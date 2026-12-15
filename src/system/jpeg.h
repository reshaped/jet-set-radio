#ifndef JGR_JPEG_H
#define JGR_JPEG_H

/* sampling modes. luma's mode sets the tile a JpegBlock holds, width by
 * height in pixels */
enum {
    JPEG_420, /* 16 by 16 */
    JPEG_422, /* 16 by 8 */
    JPEG_440, /* 8 by 16 */
    JPEG_444 /* 8 by 8 */
};

/* a symbol's Huffman code, in the low length bits of code. a length of 0
 * leaves the symbol out of the table */
typedef struct {
    unsigned short code, length;
} HuffmanCode;

/* the slots of the tables array that JpegWrite and JpegRead take. a
 * quantization table is 64 bytes in row-major order. a Huffman table is
 * HuffmanCodes indexed by symbol: 16 for DC, and 256 for AC */
enum {
    JPEG_LUMA_QUANT,
    JPEG_CHROMA_QUANT,
    JPEG_LUMA_DC,
    JPEG_CHROMA_DC,
    JPEG_LUMA_AC,
    JPEG_CHROMA_AC,
    JPEG_TABLE_COUNT
};

/* a tile of an image width by height pixels: block_width by block_height
 * pixels from (x, y). pixels holds them as 0x00RRGGBB at a stride of
 * block_width. a tile can pass the image's right and bottom edges */
typedef struct {
    unsigned width, height;
    unsigned block_width, block_height;
    unsigned x, y;
    unsigned *pixels;
} JpegBlock;

typedef struct {
    unsigned width, height;
    unsigned y_sampling; /* JPEG_420 through JPEG_444 */
} JpegInfo;

/* an image to encode. width and height must each fit in 16 bits. read must
 * fill block's whole tile: the encoder codes the pixels past the image's edges
 * too. write must take all size bytes at data, and a null write discards
 * them. a negative result from either stops the encoder */
typedef struct {
    unsigned width, height;
    int mode; /* JPEG_420 through JPEG_444 */
    int (*read)(JpegBlock *block, void *context);
    int (*write)(void *data, int size, void *context);
    void *context;
    /* JPEG_TABLE_COUNT slots, or null. a table replaces the encoder's own for
     * this image and every later one. a null slot keeps the encoder's. a
     * quantizer must be nonzero. a Huffman table's codes must be canonical:
     * assigned by length, then by symbol. a symbol the image uses needs a
     * length from 1 to 16 */
    void **tables;
} JpegWrite;

/* a stream to decode. the decoder reads jpeg with no length, so it must be a
 * whole, trusted stream. it must not overlap the workspace. without write,
 * the decoder stops after info, which it then requires */
typedef struct {
    void *jpeg;
    /* info gets the frame's size and mode, and then write gets each tile in
     * turn. write must clip a tile at the image's edges. it must copy out the
     * pixels, which the next tile reuses. a negative result from either stops
     * the decoder */
    int (*write)(JpegBlock *block, void *context);
    int (*info)(JpegInfo *frame, void *context);
    void *context;
    /* JPEG_TABLE_COUNT slots, or null. a slot that isn't null gets a copy of
     * the decoder's table once the read succeeds. without write the decoder
     * skips DQT and DHT, so a copy holds what an earlier read left */
    void **tables;
} JpegRead;

/* register work, size bytes, as the workspace both codecs share. work must
 * stay writable while registered. it returns 0, or -1 for a null work or a
 * size below 256. the port refuses a size above 256 MiB too. a refusal also
 * clears the registration. the codecs share their other buffers as well, so a
 * callback must not call into them */
int jpeg_set_work(void *work, unsigned size);
/* the JPEG codec's workspace in save_buffer, in bytes */
#define JPEG_WORK_BYTES 1024
/* encode the image options describes. read is required, even without a
 * write. it returns write's result for the end marker, or 1 without a write.
 * a negative result is an error or a callback's. write may already have taken
 * part of the stream then */
int jpeg_write_image(JpegWrite *options);
/* decode the first scan of options' stream. it returns 0, or a negative
 * error or callback result */
int jpeg_read_image(JpegRead *options);
/* fill info from the frame header of jpeg, a whole, trusted stream as
 * JpegRead's is. it returns 0, or a negative error. for a stream that ends
 * before its frame header, it returns 0 and leaves info as it was */
int jpeg_get_info(JpegInfo *info, void *jpeg);

#endif
