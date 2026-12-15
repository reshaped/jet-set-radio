#ifndef JGR_FONT3D_H
#define JGR_FONT3D_H

#include "task/transition_private.h"
#include "motion/motion.h"

/* a code below FONT3D_JAPANESE_MIN is in the English font, and any other in
 * the Japanese. FONT3D_LONG_VOWEL is in the Japanese font too */
enum {
    ENGLISH_GLYPHS = FONT3DE_COUNT,
    JAPANESE_GLYPHS = 72,
    EDITOR_SHAPES = 5,
    FONT3D_MODELS_PER_GLYPH = EDITOR_SHAPES,
    FONT3D_JAPANESE_MIN = 0x8300,
    FONT3D_LONG_VOWEL = 0x815b
};

/* a letter of the graffiti editor. shapes holds its left, up, right, down
 * and center models. the editor blends them into model by blend_x and
 * blend_y */
typedef struct {
    unsigned code;
    float blend_x, blend_y;
    Model *shapes[EDITOR_SHAPES];
    Model *model;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
} EditorLetter;

typedef EditorLetter FontLetter;

/* load letter->code's glyph into demo_buffer. once the glyph loads, the task
 * frees letter's shapes and model, and copies the glyph's models into shapes.
 * model gets a copy of the center shape. letter->code must stay in one font
 * until the glyph loads. the original picks the font from it again then. on a
 * code neither font holds, the original's create_font3d never returns, and
 * the port ends the task instead */
Task *create_font3d(Task *parent, FontLetter *letter);

/* each table is a struct, which copies by assignment. the original copies
 * each to the stack before reading it */
typedef struct {
    TransitionStep steps[2];
} FontScript;
typedef struct {
    unsigned code[ENGLISH_GLYPHS];
} EnglishCodes;
typedef struct {
    unsigned code[JAPANESE_GLYPHS];
} JapaneseCodes;
typedef struct {
    Model *list[ENGLISH_GLYPHS * FONT3D_MODELS_PER_GLYPH];
} EnglishModels;
typedef struct {
    Model *list[JAPANESE_GLYPHS * FONT3D_MODELS_PER_GLYPH];
} JapaneseModels;

extern FontScript font3d_texture_script, font3d_model_script;
/* in each font, code[n] is the character code of its archive's member n.
 * list[FONT3D_MODELS_PER_GLYPH * n] starts that member's models */
extern EnglishCodes font3d_english_codes;
extern JapaneseCodes font3d_japanese_codes;
extern EnglishModels font3d_english_models;
extern JapaneseModels font3d_japanese_models;

#endif
