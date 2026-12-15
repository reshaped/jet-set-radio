#include "draw/rectangle.h"
#include "save/graffiti_jpeg.h"
#include "archives/buffers.h"
#include "editor/editor_draw_ui.h"
#include "editor/editor_save.h"
#include "task/pool.h"
#include "save/backup.h"
#include "system/jpeg.h"

#ifdef __MWERKS__
/* the title's place in the file, demo_buffer + 4, after its length */
extern unsigned char graffiti_save_title[];
unsigned strlen(const char *);
#else
#include <string.h>
#define graffiti_save_title (demo_buffer + 4)
#endif
void njRenderTextureNum(unsigned index);

/* the four length words before the JPEG, in bytes */
#define HEADER_LENGTHS 16

/* strength reduction is off for editor_build_graffiti, the file's one
 * function */
#pragma opt_strength_reduction off
/* each field of the file in demo_buffer follows a four-byte length. the
 * fields are the title, the description, an empty one, the alpha mask and
 * the JPEG. the strings have no terminators. mask byte i >> 3 has bit i & 7
 * set where pixel i's alpha is nonzero */
void editor_build_graffiti(EditorSave *save)
{
    RenderScreen screen = graffiti_screen;

    njSetScreen(&screen);
    if (save->target) {
        GraffitiSizes mask = graffiti_mask_bytes;
        GraffitiSizes limit = graffiti_save_bytes;
        int title_len, description_len, extra_len, mask_size, jpeg_size;
        TextureList *target;
        unsigned short *pixels;
        unsigned char *header;
        unsigned count, i, offset, alpha;
        unsigned char *mask_data;
        register unsigned char *byte;
        register unsigned value;
        int n, size;
        unsigned char *jpeg, *data, *work;
        unsigned off, layer;

        /* render the paint and the lettering into CANVAS_WORK, over black.
         * the loop passes over CANVAS_WORK, whose depth is 0.
         * mask_texture_buffer then makes the black transparent */
        draw_rectangle(0, 0, 640, 480, -32767, 0xff000000, NJD_FILL);
        layer = 0;
        off = 0;
        do {
            float depth = *(float *)((char *)preview_depth + off);
            if (depth != 0.0F) {
                njControl3D(0);
                draw_texture_buffer(save->target, layer, 0, 0, depth, 32);
            }
            ++layer;
            off += sizeof(float);
        } while (layer < CANVAS_COUNT);
        target = save->target;
        njSetTexture(target);
        njRenderTextureNum(CANVAS_WORK);
        target = save->target;
        mask_texture_buffer(target, CANVAS_WORK);
        pixels = TEXINFO_PIXELS(
            (TextureInfo *)save->target->textures[CANVAS_WORK].filename);

        header = demo_buffer;
        title_len = strlen(EDITOR_LABEL(LABEL_FILE_TITLE));
        njMemCopy(header, &title_len, 4);
        header += 4;
        njMemCopy(header, EDITOR_LABEL(LABEL_FILE_TITLE), title_len);
        data = graffiti_save_title + title_len;
        description_len = strlen(EDITOR_LABEL(LABEL_FILE_DESCRIPTION));
        njMemCopy(data, &description_len, 4);
        njMemCopy(data + 4, EDITOR_LABEL(LABEL_FILE_DESCRIPTION),
                  description_len);
        data += 4;
        data += description_len;
        extra_len = 0;
        njMemCopy(data, &extra_len, 4);
        data += 4;
        data += extra_len;

        mask_size = mask.values[save->size];
        njMemCopy(data, &mask_size, 4);
        clear_bytes(data + 4, mask_size);
        count = graffiti_width[save->size] * graffiti_height[save->size];
        i = 0;
        if (i < count) {
            alpha = 0xf000; /* a 16-bit pixel's four alpha bits */
            offset = i;
            do {
                mask_data = data + 4;
                if (*(unsigned short *)((char *)pixels + offset) & alpha) {
                    byte = mask_data + (i >> 3);
                    /* the original loads the byte with MOV.B, which
                     * sign-extends it. the cast below drops the extension */
#ifdef __MWERKS__
                    /* clang-format off */
                    asm { MOV.B @byte, value }
/* clang-format on */
#else
                    value = *byte;
#endif
                    value = (unsigned char)value;
                    *byte = value | (1U << (i & 7));
                }
                ++i;
                offset += sizeof(*pixels);
            } while (i < count);
        }
        data += 4;
        data += mask_size;
        /* @bug the JPEG may take limit - size bytes, but the final check also
         * counts its own length word. a JPEG within 4 bytes of that capacity
         * encodes, then fails the save */
        size = HEADER_LENGTHS + title_len + description_len + mask_size;
        jpeg = data + 4;
        work = save_buffer;
        jpeg_set_work(work, JPEG_WORK_BYTES);
        n = save->size;
        jpeg_size =
            encode_graffiti_jpeg(jpeg, pixels, graffiti_width[n],
                                 graffiti_height[n], limit.values[n] - size);
        clear_texture_buffer(save->target, CANVAS_WORK);
        if (jpeg_size < 0) {
            save->bytes = -1;
            return;
        }
        njMemCopy(data, &jpeg_size, 4);
        save->bytes = size + 4 + jpeg_size;
        if (save->bytes > limit.values[save->size]) {
            save->bytes = -1;
        }
    }
}
