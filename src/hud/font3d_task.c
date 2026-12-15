#include "hud/font3d.h"
#include "motion/model_pool.h"

void update_font3d(Task *);
void draw_font3d(Task *);
void init_font3d(Task *, void *);
void destroy_font3d(Task *);

typedef struct {
    Task task;
    FontLetter *letter;
    unsigned index;
#ifdef NONMATCHING
    /* is_japanese says which font init found index in, so update doesn't
     * read letter->code again. lookup_failed marks a code neither font
     * holds */
    int is_japanese;
    int lookup_failed;
#endif
} FontModelTask;

Task *create_font3d(Task *parent, FontLetter *letter)
{
    return create_task_with_arg(parent, update_font3d, draw_font3d, init_font3d,
                                destroy_font3d, sizeof(FontModelTask),
                                TASK_FONT3D, letter, 0);
}

void init_font3d(Task *base, void *arg)
{
    FontModelTask *task = (FontModelTask *)base;
    FontScript script = font3d_model_script;
    unsigned i, code;

    task->letter = arg;
#ifdef NONMATCHING
    task->lookup_failed = 0;
#endif
    code = task->letter->code;
    if (code < FONT3D_JAPANESE_MIN && code != FONT3D_LONG_VOWEL) {
        EnglishCodes codes = font3d_english_codes;
        for (i = 0;; ++i) {
            if (i > ENGLISH_GLYPHS - 1) {
#ifdef NONMATCHING
                task->lookup_failed = 1;
                return;
#else
                for (;;) {
                }
#endif
            }
            if (code == codes.code[i]) {
                break;
            }
        }
#ifdef NONMATCHING
        task->is_japanese = 0;
#endif
        script.steps[0].command = LOAD_FONT_ENGLISH;
    } else {
        JapaneseCodes codes = font3d_japanese_codes;
        for (i = 0;; ++i) {
            if (i > JAPANESE_GLYPHS - 1) {
#ifdef NONMATCHING
                task->lookup_failed = 1;
                return;
#else
                for (;;) {
                }
#endif
            }
            if (code == codes.code[i]) {
                break;
            }
        }
#ifdef NONMATCHING
        task->is_japanese = 1;
#endif
        script.steps[0].command = LOAD_FONT_JAPANESE;
    }
    task->index = i;
    script.steps[0].value = i;
    CREATE_TRANSITION(base, script.steps);
}

/* list[FONT3D_MODELS_PER_GLYPH * index + slot], spelled in shifts as the
 * original's code computes it */
#define GLYPH_MODEL(table, index, slot)                                        \
    (&(table).list[slot])[((index) << 2) + (unsigned)(index)]

static inline void clear_position(Vec3 *v)
{
    v->x = v->y = v->z = 0;
}

void update_font3d(Task *base)
{
    FontModelTask *task = (FontModelTask *)base;
    FontLetter *letter;
    Model *source0, *source1, *source2, *source3, *source4;

#ifdef NONMATCHING
    if (task->lookup_failed) {
        delete_task(base);
        return;
    }
#endif

    if (find_task(TASK_TRANSITION)) {
        return;
    }

    letter = task->letter;
    {
        EnglishModels english = font3d_english_models;
        JapaneseModels japanese = font3d_japanese_models;

#ifdef NONMATCHING
        if (!task->is_japanese) {
#else
        if (letter->code < FONT3D_JAPANESE_MIN &&
            letter->code != FONT3D_LONG_VOWEL) {
#endif
            source0 = GLYPH_MODEL(english, task->index, 0);
            source1 = GLYPH_MODEL(english, task->index, 1);
            source2 = GLYPH_MODEL(english, task->index, 2);
            source3 = GLYPH_MODEL(english, task->index, 3);
            source4 = GLYPH_MODEL(english, task->index, 4);
        } else {
            source0 = GLYPH_MODEL(japanese, task->index, 0);
            source1 = GLYPH_MODEL(japanese, task->index, 1);
            source2 = GLYPH_MODEL(japanese, task->index, 2);
            source3 = GLYPH_MODEL(japanese, task->index, 3);
            source4 = GLYPH_MODEL(japanese, task->index, 4);
        }
    }

    free_model(letter->shapes[0]);
    letter->shapes[0] = copy_model(source0);
    free_model(letter->shapes[1]);
    letter->shapes[1] = copy_model(source1);
    free_model(letter->shapes[2]);
    letter->shapes[2] = copy_model(source2);
    free_model(letter->shapes[3]);
    letter->shapes[3] = copy_model(source3);
    free_model(letter->shapes[4]);
    letter->shapes[4] = copy_model(source4);

    clear_position(&letter->shapes[0]->position);
    clear_position(&letter->shapes[1]->position);
    clear_position(&letter->shapes[2]->position);
    clear_position(&letter->shapes[3]->position);
    clear_position(&letter->shapes[4]->position);

    free_model(letter->model);
    letter->model = copy_model(letter->shapes[4]);
    delete_task(base);
}

void draw_font3d(Task *task)
{
}
void destroy_font3d(Task *task)
{
}
