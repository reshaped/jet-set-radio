#include "archives/buffers.h"
#include "task/demo_capture.h"
#include "task/stage.h"
#include "task/stack.h"
#include "draw/texture_buffer.h"

#define CAPTURE_ATTRIBUTES (TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX)
#define CAPTURE_TILE ((unsigned short *)CAPTURE_TILE_BUFFER)

/* the global indexes of captures C, B and A, and of the tile */
enum {
    CAPTURE_INDEX_C = 700,
    CAPTURE_INDEX_B,
    CAPTURE_INDEX_A,
    CAPTURE_INDEX_TILE
};
/* the texture types of a square, of the tile and of a rectangle. a
 * rectangle's is NJD_TEXFMT_RECTANGLE, to which capture_formats adds a color
 * format */
enum { SQUARE_TYPE = 0x302, TILE_TYPE = 0x402, RECTANGLE_TYPE = 0x900 };
/* a square capture's side, a rectangle capture's height and the tile's side,
 * in pixels */
enum { SQUARE_SIDE = 512, RECTANGLE_HEIGHT = 128, TILE_SIDE = 256 };
/* the widths of rectangle captures C, B and A */
enum {
    RECTANGLE_WIDTH_C = 512,
    RECTANGLE_WIDTH_B = 256,
    RECTANGLE_WIDTH_A = 128
};

#ifdef __MWERKS__
/* with common subexpressions off, each call below computes its own
 * arguments rather than reusing another call's */
#pragma opt_common_subs off
typedef void (*TextureSetup)(TextureInfo *, unsigned short *, int, int);

static inline TextureSetup texture_setup(void)
{
    register TextureSetup fn;
    /* clang-format off */
    asm { MOV.L njSetTextureInfo, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_height(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

static inline unsigned capture_format(const unsigned *table, unsigned flag)
{
    return table[flag & 255];
}

/* njSetTextureInfo, with its fifth argument h pushed by hand (stack.h). the
 * push leaves the addresses of info and formats a word low. &info[0].type and
 * &formats.format[1], each a word past its local's start, add the word back */
#define SETUP_RECTANGLE(image, w, h, flag)                                     \
    do {                                                                       \
        push_int_argument(h);                                                  \
        texture_setup()(                                                       \
            (TextureInfo *)&info[0].type, (unsigned short *)(image),           \
            RECTANGLE_TYPE | capture_format(&formats.format[1], flag), w);     \
        pop_height();                                                          \
    } while (0)
#else
#define SETUP_RECTANGLE(image, w, h, flag)                                     \
    njSetTextureInfo(&info[0], (unsigned short *)(image),                      \
                     RECTANGLE_TYPE | formats.format[flag], w, h)
#endif

#define WIDE_RECTANGLE(image, w, flag)                                         \
    SETUP_RECTANGLE(image, w, RECTANGLE_HEIGHT, flag)
#define SMALL_RECTANGLE(image, w, flag)                                        \
    do {                                                                       \
        int height = RECTANGLE_HEIGHT;                                         \
        int width = w;                                                         \
        SETUP_RECTANGLE(image, width, height, flag);                           \
    } while (0)

#define LOAD_SECOND(group, image, format, size, index)                         \
    do {                                                                       \
        TextureInfo *second = &info[1];                                        \
        njSetTextureInfo(second, (unsigned short *)(image), format, size,      \
                         size);                                                \
        njSetTextureName(&capture_names_##group[1], second, index,             \
                         CAPTURE_ATTRIBUTES);                                  \
    } while (0)

/* a square capture's two textures are one 512-by-512 image, under one global
 * index */
#define LOAD_SQUARE(group, mask, pixels, number)                               \
    do {                                                                       \
        if (flags & (mask)) {                                                  \
            release_demo_textures(mask);                                       \
            {                                                                  \
                unsigned short *image = (unsigned short *)(pixels);            \
                int type = SQUARE_TYPE;                                        \
                njSetTextureInfo(&info[0], image, type, SQUARE_SIDE,           \
                                 SQUARE_SIDE);                                 \
                {                                                              \
                    unsigned index = number;                                   \
                    njSetTextureName(&capture_names_##group[0], &info[0],      \
                                     index, CAPTURE_ATTRIBUTES);               \
                }                                                              \
            }                                                                  \
            LOAD_SECOND(group, pixels, SQUARE_TYPE, SQUARE_SIDE, number);      \
            njLoadTexture(&capture_list_##group);                              \
            capture_##group = &capture_list_##group;                           \
        }                                                                      \
    } while (0)

/* a rectangle capture's second texture is the 256-by-256 tile, which all
 * three share. a capture already loaded keeps its list and reloads both
 * textures' pixels */
#define LOAD_RECTANGLE(group, mask, pixels, width, number, setup)              \
    do {                                                                       \
        if (flags & (mask)) {                                                  \
            if (capture_##group) {                                             \
                njSetTexture(capture_##group);                                 \
                njReLoadTextureNum(0, (void *)(pixels), TEXTURE_MEMORY, 0);    \
                njReLoadTextureNum(1, CAPTURE_TILE, TEXTURE_MEMORY, 0);        \
            } else {                                                           \
                setup(pixels, width, texture_flag_##group);                    \
                njSetTextureName(&capture_names_##group[0], &info[0], number,  \
                                 CAPTURE_ATTRIBUTES);                          \
                LOAD_SECOND(group, CAPTURE_TILE, TILE_TYPE, TILE_SIDE,         \
                            CAPTURE_INDEX_TILE);                               \
                njLoadTexture(&capture_list_##group);                          \
                capture_##group = &capture_list_##group;                       \
            }                                                                  \
        }                                                                      \
    } while (0)

void prepare_transition(int flags)
{
    TextureInfo info[2];
    CaptureFormats formats = capture_formats;

    if (flags & TEXTURE_SQUARE) {
        LOAD_SQUARE(c, TEXTURE_C, CAPTURE_SQUARE_C, CAPTURE_INDEX_C);
        LOAD_SQUARE(b, TEXTURE_B, CAPTURE_SQUARE_B, CAPTURE_INDEX_B);
        LOAD_SQUARE(a, TEXTURE_A, CAPTURE_SQUARE_A, CAPTURE_INDEX_A);
        return;
    }

    LOAD_RECTANGLE(c, TEXTURE_C, CAPTURE_RECT_C, RECTANGLE_WIDTH_C,
                   CAPTURE_INDEX_C, WIDE_RECTANGLE);
    LOAD_RECTANGLE(b, TEXTURE_B, CAPTURE_RECT_B, RECTANGLE_WIDTH_B,
                   CAPTURE_INDEX_B, SMALL_RECTANGLE);
    LOAD_RECTANGLE(a, TEXTURE_A, CAPTURE_RECT_A, RECTANGLE_WIDTH_A,
                   CAPTURE_INDEX_A, SMALL_RECTANGLE);
}
