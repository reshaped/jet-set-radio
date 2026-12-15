#include "save/graffiti_jpeg.h"
#include "archives/buffers.h"
#include "editor/editor2d.h"
#include "ninja_memory.h"
#include "graffiti/graffiti_menu.h"
#include "textures/texture.h"
#include "save/settings.h"
#include "system/jpeg.h"
#ifdef NONMATCHING
#include <string.h>
#endif

/* demo_buffer's address in all four symbol tables. load_graffiti_entry has
 * the reader copy the file there. the port reads demo_buffer itself */
#define GRAFFITI_FILE ((unsigned char *)0x8c800000)

/* a custom or saved design's file holds five fields: the name, the
 * description, a field refresh_graffiti_entry skips, the mask and the JPEG.
 * each field is an int length, then that many bytes. the mask has a bit a
 * pixel, low bit first, set where the pixel is opaque. labels[1] takes the
 * description's first LINE_BYTES, and labels[2] takes the rest. LABEL_MAX and
 * DESCRIPTION_MAX are the longest name and description that labels holds */
#define LENGTH_BYTES 4
#define LINE_BYTES 16
#define SECOND_LINE (LENGTH_BYTES + LINE_BYTES)
#define LABEL_MAX (LABEL_BYTES - 1)
#define DESCRIPTION_MAX (LINE_BYTES + LABEL_MAX)

/* a DreamKey file's JPEG lies DREAMKEY_HEADER_BYTES into its save data.
 * GRAFFITI_OPAQUE is a pixel's top bit, and GRAFFITI_RGB the bits under it */
enum {
    DREAMKEY_HEADER_BYTES = 64,
    GRAFFITI_OPAQUE = 0x8000,
    GRAFFITI_RGB = 0x7fff
};

#ifdef NONMATCHING
/* MARKER_PREFIX opens each JPEG marker. the rest are the bytes that follow it
 * in the markers validate_jpeg_span reads. MARKER_STUFFED after MARKER_PREFIX
 * is a data byte of 0xff, not a marker. SHORTEST_JPEG is the bytes of a start
 * marker and an end marker */
enum {
    MARKER_PREFIX = 0xff,
    MARKER_STUFFED = 0x00,
    MARKER_TEM = 0x01,
    MARKER_RST0 = 0xd0,
    MARKER_RST7 = 0xd7,
    MARKER_SOI = 0xd8,
    MARKER_EOI = 0xd9,
    MARKER_SOS = 0xda,
    SHORTEST_JPEG = 4
};

/* whether data[0..len) holds a JPEG from its start marker to an end marker,
 * with every segment inside len. jpeg_get_info and the decoder take no
 * length, so the port checks the stream first */
static int validate_jpeg_span(const unsigned char *data, unsigned len)
{
    unsigned pos = 2;
    if (!data || len < SHORTEST_JPEG || data[0] != MARKER_PREFIX ||
        data[1] != MARKER_SOI) {
        return 0;
    }
    while (pos < len) {
        unsigned char marker;
        unsigned seg_len;
        if (data[pos] != MARKER_PREFIX) {
            return 0;
        }
        while (pos < len && data[pos] == MARKER_PREFIX) {
            ++pos;
        }
        if (pos >= len) {
            return 0;
        }
        marker = data[pos++];
        if (marker == MARKER_EOI) {
            return 1;
        }
        if (marker == MARKER_STUFFED || marker == MARKER_TEM ||
            (marker >= MARKER_RST0 && marker <= MARKER_SOI)) {
            continue;
        }
        if (len - pos < 2) {
            return 0;
        }
        seg_len = ((unsigned)data[pos] << 8) | data[pos + 1];
        if (seg_len < 2 || seg_len > len - pos) {
            return 0;
        }
        pos += seg_len;
        if (marker == MARKER_SOS) {
            while (pos < len) {
                if (data[pos] != MARKER_PREFIX) {
                    ++pos;
                    continue;
                }
                while (pos < len && data[pos] == MARKER_PREFIX) {
                    ++pos;
                }
                if (pos >= len) {
                    return 0;
                }
                if (data[pos] == MARKER_STUFFED ||
                    (data[pos] >= MARKER_RST0 && data[pos] <= MARKER_RST7)) {
                    ++pos;
                    continue;
                }
                if (data[pos] == MARKER_EOI) {
                    return 1;
                }
                --pos;
                break;
            }
        }
    }
    return 0;
}
#endif

int refresh_graffiti_entry(GraffitiMenu *menu)
{
    JpegInfo info;
    GraffitiBuffers buffers = graffiti_pixel_buffers;
    int name_length, text_length, data_length, mask_length, jpeg_length;
    unsigned char *mask;
    unsigned char *jpeg;
    unsigned count, i;
    unsigned short *pixels;
    int dreamkey;
    unsigned dreamkey_first;
    int result;
    void *work;
#ifdef NONMATCHING
    if (!menu || menu->size < 0 || menu->size >= GRAFFITI_SIZES) {
        return 0;
    }
#endif
    dreamkey_first = GRAFFITI_PER_SIZE + menu->custom_counts[menu->size] +
                     menu->save_counts[menu->size];
    dreamkey = 0;

#ifdef NONMATCHING
    {
        unsigned payload_len = graffiti_reader_payload_size();
        unsigned char *file_buf = demo_buffer;
        if (!READER || payload_len == 0) {
            return 0;
        }
        count = (unsigned)graffiti_width[menu->size] *
                (unsigned)graffiti_height[menu->size];
        mask = 0;
        if ((unsigned)menu->selected[menu->size] >= dreamkey_first &&
            (unsigned)menu->selected[menu->size] <
                dreamkey_first + menu->dreamkey_count) {
            unsigned offset = 0;
            unsigned icons = (unsigned)READER->icon_count;
            /* the port keeps the original's offsets, with the bug tagged at
             * them below */
            switch (READER->visual_type) {
            case 3:
                offset = ((icons << 6) - icons) << 7;
                break;
            case 2:
                offset = (((icons << 6) - icons) << 6) + 512U;
                break;
            case 1:
                offset = (((icons << 6) - icons) << 6) + 256U;
                break;
            default:
                break;
            }
            if (offset > payload_len ||
                payload_len - offset <= DREAMKEY_HEADER_BYTES) {
                return 0;
            }
            offset += DREAMKEY_HEADER_BYTES;
            jpeg = file_buf + offset;
            if (!validate_jpeg_span(jpeg, payload_len - offset)) {
                return 0;
            }
            dreamkey = 1;
        } else {
            unsigned pos = 0;
            unsigned need_mask = (count + 7U) >> 3;
            unsigned char *name, *text;
            if (payload_len - pos < LENGTH_BYTES) {
                return 0;
            }
            name = file_buf + pos;
            njMemCopy(&name_length, name, LENGTH_BYTES);
            pos += LENGTH_BYTES;
            if (name_length < 0 || name_length > LABEL_MAX ||
                (unsigned)name_length > payload_len - pos) {
                return 0;
            }
            pos += (unsigned)name_length;
            if (payload_len - pos < LENGTH_BYTES) {
                return 0;
            }
            text = file_buf + pos;
            njMemCopy(&text_length, text, LENGTH_BYTES);
            pos += LENGTH_BYTES;
            if (text_length < 0 || text_length > DESCRIPTION_MAX ||
                (unsigned)text_length > payload_len - pos) {
                return 0;
            }
            pos += (unsigned)text_length;
            if (payload_len - pos < LENGTH_BYTES) {
                return 0;
            }
            njMemCopy(&data_length, file_buf + pos, LENGTH_BYTES);
            pos += LENGTH_BYTES;
            if (data_length < 0 || (unsigned)data_length > payload_len - pos) {
                return 0;
            }
            pos += (unsigned)data_length;
            if (payload_len - pos < LENGTH_BYTES) {
                return 0;
            }
            njMemCopy(&mask_length, file_buf + pos, LENGTH_BYTES);
            pos += LENGTH_BYTES;
            if (mask_length < 0 || (unsigned)mask_length < need_mask ||
                (unsigned)mask_length > payload_len - pos) {
                return 0;
            }
            mask = file_buf + pos;
            pos += (unsigned)mask_length;
            if (payload_len - pos < LENGTH_BYTES) {
                return 0;
            }
            njMemCopy(&jpeg_length, file_buf + pos, LENGTH_BYTES);
            pos += LENGTH_BYTES;
            if (jpeg_length <= 0 || (unsigned)jpeg_length > payload_len - pos) {
                return 0;
            }
            jpeg = file_buf + pos;
            if (!validate_jpeg_span(jpeg, (unsigned)jpeg_length)) {
                return 0;
            }
            memset(menu->labels, 0, sizeof(menu->labels));
            decode_graffiti_text((unsigned char *)menu->labels[0],
                                 name + LENGTH_BYTES, name_length);
            if (text_length <= LINE_BYTES) {
                decode_graffiti_text((unsigned char *)menu->labels[1],
                                     text + LENGTH_BYTES, text_length);
                menu->labels[2][0] = 0;
            } else {
                decode_graffiti_text((unsigned char *)menu->labels[1],
                                     text + LENGTH_BYTES, LINE_BYTES);
                decode_graffiti_text((unsigned char *)menu->labels[2],
                                     text + SECOND_LINE,
                                     text_length - LINE_BYTES);
            }
        }
    }
#else
    if ((unsigned)menu->selected[menu->size] >= dreamkey_first &&
        (unsigned)menu->selected[menu->size] <
            dreamkey_first + menu->dreamkey_count) {
        jpeg = GRAFFITI_FILE;
        /* @bug the offset reaches the save data only for one icon and visual
         * type 0 or 2. the reader's copy starts past the header and the first
         * icon. the save data lies past the other icons and the visual.
         * sdk/shinobi/vmsutil.c sizes the visual at 8064, 4544 and 2048 bytes
         * for types 1, 2 and 3. the switch below adds icon_count * 4032 + 256
         * for type 1, icon_count * 4032 + 512 for type 2 and
         * icon_count * 8064 for type 3 */
        switch (READER->visual_type) {
        case 3:
            jpeg += (((READER->icon_count << 6) - (unsigned)READER->icon_count)
                     << 7);
            break;
        case 2:
            jpeg += (((READER->icon_count << 6) - (unsigned)READER->icon_count)
                     << 6) +
                    512;
            break;
        case 1:
            jpeg += (((READER->icon_count << 6) - (unsigned)READER->icon_count)
                     << 6) +
                    256;
            break;
        }
        jpeg += DREAMKEY_HEADER_BYTES;
        dreamkey = 1;
    } else {
        unsigned char *name, *text, *data;
        name = GRAFFITI_FILE;
        njMemCopy(&name_length, name, LENGTH_BYTES);
        text = GRAFFITI_FILE + LENGTH_BYTES + name_length;
        njMemCopy(&text_length, text, LENGTH_BYTES);
        data = text + LENGTH_BYTES;
        data += text_length;
        njMemCopy(&data_length, data, LENGTH_BYTES);
        mask = data + LENGTH_BYTES;
        mask += data_length;
        njMemCopy(&mask_length, mask, LENGTH_BYTES);
        mask += LENGTH_BYTES;
        jpeg = mask + mask_length;
        njMemCopy(&jpeg_length, jpeg, LENGTH_BYTES);
        jpeg += LENGTH_BYTES;
        decode_graffiti_text((unsigned char *)menu->labels[0],
                             name + LENGTH_BYTES, name_length);
        menu->labels[0][name_length] = 0;
        if (text_length <= LINE_BYTES) {
            decode_graffiti_text((unsigned char *)menu->labels[1],
                                 text + LENGTH_BYTES, text_length);
            menu->labels[1][text_length] = 0;
            menu->labels[2][0] = 0;
        } else {
            decode_graffiti_text((unsigned char *)menu->labels[1],
                                 text + LENGTH_BYTES, LINE_BYTES);
            menu->labels[1][LINE_BYTES] = 0;
            decode_graffiti_text((unsigned char *)menu->labels[2],
                                 text + SECOND_LINE, text_length - LINE_BYTES);
            menu->labels[2][text_length - LINE_BYTES] = 0;
        }
    }
#endif
    work = save_buffer;
    pixels = buffers.by_size[menu->size];
    if (jpeg_set_work(work, JPEG_WORK_BYTES) < 0) {
        return 0;
    }
    if (jpeg_get_info(&info, jpeg) < 0) {
        return 0;
    }
    if (dreamkey) {
        result =
            decode_graffiti_jpeg(jpeg, menu->size, graffiti_drop_background);
    } else {
        result = decode_graffiti_jpeg(jpeg, menu->size, 0);
    }
    if (result < 0) {
        return 0;
    }
    count = graffiti_width[menu->size] * graffiti_height[menu->size];
    if (dreamkey) {
        return 1;
    }
    for (i = 0; i < count; ++i) {
        if (mask[i >> 3] & (1 << (i & 7))) {
            pixels[i] |= GRAFFITI_OPAQUE;
        } else {
            pixels[i] &= GRAFFITI_RGB;
        }
    }
    return 1;
}
