/* the selector's models, a quad each, and the selected button's pulse */
#include "assets.h"
#include "selector.h"
#include "motion/angles.h"
#include "motion/keyframes.h"
#include "motion/mesh.h"

#define TEXTURE(id, path)                                                      \
    static TextureName id##_name = {path, 0, 0};                               \
    static TextureList id = {&id##_name, 1}

typedef struct {
    unsigned short type, size;
    unsigned diffuse, ambient;
} Material;

typedef struct {
    Material material;
    unsigned short texture, filter;
    unsigned short strip, size, count, length;
    /* a vertex index, then U and V in 256ths of the sheet */
    unsigned short corners[4][3];
    unsigned short end;
} TexturedStrip;

typedef struct {
    unsigned short type, size, first, count;
    struct {
        Vec3 position, normal;
    } corners[4];
    unsigned end;
} Vertices;

enum {
    VERTEX_NORMAL = 41,
    STRIP = 0x0340,
    STRIP_UV = 0x0341,
    USE_ALPHA = 0x0800
};
/* a chunk's size counts its words after the size. a material or a strip
 * counts 16-bit words, and vertices count 32-bit words */
#define MATERIAL_SIZE 4
#define STRIP_SIZE 6
#define STRIP_UV_SIZE 14
#define VERTICES_SIZE 25

#define MATERIAL {0x2513, MATERIAL_SIZE, 0xffffffff, 0xff7f7f7f}
#define UV_STRIP(id, flags, left, top, right, bottom)                          \
    static TexturedStrip id##_strip = {MATERIAL,                               \
                                       0x3408,                                 \
                                       0x4000,                                 \
                                       STRIP_UV | (flags),                     \
                                       STRIP_UV_SIZE,                          \
                                       1,                                      \
                                       4,                                      \
                                       {{3, right, bottom},                    \
                                        {2, right, top},                       \
                                        {1, left, bottom},                     \
                                        {0, left, top}},                       \
                                       CHUNK_END}

/* QUAD lays its corners in the XZ plane, x and z out from the center. their
 * normals point along +Y, and radius is their distance from the center.
 * PANEL's quarter turn about X stands the quad up parallel to the screen */
#define CORNER(x, z) {{x, 0, z}, {0, 1, 0}}
#define QUAD(id, x, z, radius)                                                 \
    static Vertices id##_vertices = {                                          \
        VERTEX_NORMAL,                                                         \
        VERTICES_SIZE,                                                         \
        0,                                                                     \
        4,                                                                     \
        {CORNER(-x, -z), CORNER(-x, z), CORNER(x, -z), CORNER(x, z)},          \
        CHUNK_END};                                                            \
    static Mesh id##_mesh = {                                                  \
        (int *)&id##_vertices, &id##_strip, {0, 0, 0}, radius}

#define UNIT_PANEL (MODEL_SKIP_CHILDREN | MODEL_UNIT_SCALE)
#define PANEL(id, flags, x, y, z, sx)                                          \
    {flags, &id##_mesh, {x, y, z}, {ANGLE_QUARTER_TURN, 0, 0}, {sx, 1, 1}, 0, 0}

TEXTURE(buttons, menu_sheet);

#define BUTTON(id, x, left, top, right, bottom)                                \
    UV_STRIP(id, USE_ALPHA, left, top, right, bottom);                         \
    QUAD(id, 6, 2.5F, 6.5F);                                                   \
    Model id = PANEL(id, UNIT_PANEL, x, 11.21996F, 0.016755F, 1)

BUTTON(pal_button, -16, 0, 0, 121, 50);
BUTTON(ntsc_button, 0, 0, 49, 120, 100);
BUTTON(french_test_model, 15.99999F, 120, 0, 241, 51);
BUTTON(spanish_test_model, 15.99999F, 120, 49, 241, 100);
BUTTON(test_button, 15.99999F, 0, 99, 121, 150);

static struct {
    Material material;
    unsigned short strip, size, count, length;
    unsigned short corners[4], end;
} background_strip = {MATERIAL, STRIP,        STRIP_SIZE, 1,
                      4,        {3, 2, 1, 0}, CHUNK_END};
QUAD(background, 32, 24, 40);
Model menu_background =
    PANEL(background, UNIT_PANEL | MODEL_UNIT_POSITION, 0, 0, 0, 1);

TEXTURE(test_pattern, test_sheet);
UV_STRIP(test, 0, 0, 0, 160, 119);
QUAD(test, 32, 24, 40);
Model test_screen = PANEL(test, UNIT_PANEL | MODEL_UNIT_POSITION, 0, 0, 0, 1);

UV_STRIP(title, 0, 19, 190, 232, 243);
QUAD(title, 6, 2.5F, 6.5F);
Model menu_title =
    PANEL(title, MODEL_SKIP_CHILDREN, 0, 18.811829F, 0.11106F, 1.59F);

/* the selected button's pulse. over its 30 frames the scale rises from 1 to
 * 1.25 at frame 14 and falls back. each button has its own copy */
#define SCALE(frame, s)                                                        \
    {                                                                          \
        frame,                                                                 \
        {                                                                      \
            s, s, s                                                            \
        }                                                                      \
    }
#define PULSE(id)                                                              \
    static VectorKey id##_keys[] = {                                           \
        SCALE(0, 1.0F),       SCALE(1, 1.003644F),  SCALE(2, 1.013848F),       \
        SCALE(3, 1.029519F),  SCALE(4, 1.049563F),  SCALE(5, 1.072886F),       \
        SCALE(6, 1.098396F),  SCALE(7, 1.125F),     SCALE(8, 1.151603F),       \
        SCALE(9, 1.177113F),  SCALE(10, 1.200437F), SCALE(11, 1.220481F),      \
        SCALE(12, 1.236151F), SCALE(13, 1.246355F), SCALE(14, 1.25F),          \
        SCALE(15, 1.246814F), SCALE(16, 1.237852F), SCALE(17, 1.224F),         \
        SCALE(18, 1.206148F), SCALE(19, 1.185185F), SCALE(20, 1.162F),         \
        SCALE(21, 1.137481F), SCALE(22, 1.112518F), SCALE(23, 1.088F),         \
        SCALE(24, 1.064815F), SCALE(25, 1.043852F), SCALE(26, 1.026F),         \
        SCALE(27, 1.012148F), SCALE(28, 1.003185F), SCALE(29, 1.0F)};          \
    static ScaleTrack id##_track = {0, 0, id##_keys, 0, 0, 30};                \
    KeyMotion id = {&id##_track, 30,                                           \
                    CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE, 3}

PULSE(pal_motion);
PULSE(ntsc_motion);
PULSE(french_test_motion);
PULSE(spanish_test_motion);
PULSE(test_motion);

#define LABEL(id, left, top, right, bottom)                                    \
    UV_STRIP(id, 0, left, top, right, bottom);                                 \
    QUAD(id, 25.6F, 12.8F, 28.62167F);                                         \
    static Model id = PANEL(id, UNIT_PANEL, 0, -8.38269F, 0.157042F, 1)

TEXTURE(english, english_french_sheet);
LABEL(english_pal, 129, 191, 255, 254);
LABEL(english_ntsc, 129, 1, 255, 63);
LABEL(english_test, 129, 63, 255, 126);
LABEL(english_confirm, 129, 127, 255, 190);

TEXTURE(german, german_spanish_sheet);
LABEL(german_pal, 1, 191, 127, 254);
LABEL(german_ntsc, 1, 1, 127, 63);
LABEL(german_test, 1, 63, 127, 126);
LABEL(german_confirm, 1, 127, 127, 190);

TEXTURE(french, english_french_sheet);
LABEL(french_pal, 3, 191, 128, 254);
LABEL(french_ntsc, 1, 1, 127, 63);
LABEL(french_test, 1, 63, 127, 126);
LABEL(french_confirm, 1, 127, 126, 190);

TEXTURE(spanish, german_spanish_sheet);
LABEL(spanish_pal, 129, 191, 255, 254);
LABEL(spanish_ntsc, 129, 1, 255, 63);
LABEL(spanish_test, 129, 63, 255, 126);
LABEL(spanish_confirm, 129, 127, 255, 190);

float fade_opacity = 1.0F;
TextureList *test_textures = &test_pattern;
TextureList *menu_textures = &buttons;
Model *choice_models[] = {&pal_button, &ntsc_button, &test_button};
KeyMotion *choice_motions[] = {&pal_motion, &ntsc_motion, &test_motion};

/* a table by selector_language, whose Japanese and Italian entries are the
 * English ones */
#define LANGUAGES(en, de, fr, es) {&en, &en, &de, &fr, &es, &en}
Model *pal_label[] =
    LANGUAGES(english_pal, german_pal, french_pal, spanish_pal);
Model *ntsc_label[] =
    LANGUAGES(english_ntsc, german_ntsc, french_ntsc, spanish_ntsc);
Model *test_label[] =
    LANGUAGES(english_test, german_test, french_test, spanish_test);
Model *confirmation_label[] =
    LANGUAGES(english_confirm, german_confirm, french_confirm, spanish_confirm);
TextureList *language_textures[] = LANGUAGES(english, german, french, spanish);
