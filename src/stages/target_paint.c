#include "stages/stage_targets.h"
#include "motion/mesh.h"

/* the progress past its threshold over which a vertex fades in */
#define FADE_PROGRESS 32
#define FADE_SHIFT 5 /* log2 of FADE_PROGRESS */
#define OPAQUE_WHITE 0xffffffff
#define WHITE_RGB 0xffffff

/* an alternate target shows this stroke's vertices painted from the start */
#define ALTERNATE_STROKE 25

/* a paint word's stroke lies in its high half, and its threshold in the low */
#define STROKE_SHIFT 16
#define THRESHOLD_MASK 65535

void paint_target_model(TargetState *state, Model *model, TargetPaint *paint)
{
    while (model) {
#ifdef NONMATCHING
        if (!state || !paint) {
            return;
        }
        if (model->mesh && model->mesh->vertices && paint->vertices) {
#else
        if (model->mesh) {
#endif
            int *vertices;
            unsigned *strokes;
            unsigned count, color, i, stride, color_word;
            vertices = model->mesh->vertices;
            strokes = paint->vertices;
            switch (vertices[0] & TARGET_VERTEX_TYPE_MASK) {
            case TARGET_XYZ_COLOR:
                stride = TARGET_XYZ_WORDS;
                color_word = TARGET_XYZ_WORDS - 1;
                break;
            case TARGET_XYZ_NORMAL_COLOR:
                stride = TARGET_XYZ_NORMAL_WORDS;
                color_word = TARGET_XYZ_NORMAL_WORDS - 1;
                break;
            default:
                stride = 0;
                color_word = 0;
                break;
            }
            if (stride) {
#ifdef NONMATCHING
                count = (unsigned)vertices[1] >> TARGET_COUNT_SHIFT;
#else
                count = vertices[1] >> TARGET_COUNT_SHIFT;
#endif
                for (i = 0; i < count; ++i) {
                    if (state->alternate &&
                        (strokes[i] >> STROKE_SHIFT) == ALTERNATE_STROKE) {
                        color = OPAQUE_WHITE;
                    } else if ((strokes[i] >> STROKE_SHIFT) < state->stroke) {
                        color = OPAQUE_WHITE;
                    } else if (state->stroke == (strokes[i] >> STROKE_SHIFT)) {
                        if (state->progress >= (strokes[i] & THRESHOLD_MASK)) {
                            unsigned distance =
                                state->progress - (strokes[i] & THRESHOLD_MASK);
                            if (distance >= FADE_PROGRESS) {
                                color = OPAQUE_WHITE;
                            } else {
                                /* the alpha is distance * 255 / 32 */
                                color = ((((distance << 8) - distance) >>
                                          FADE_SHIFT)
                                         << 24) |
                                        WHITE_RGB;
                            }
                        } else {
                            color = 0;
                        }
                    } else {
                        color = 0;
                    }
                    vertices[i * stride + TARGET_HEADER_WORDS + color_word] =
                        color;
                }
            }
        }
        paint_target_model(state, model->child, paint->child);
        model = model->sibling;
        paint = paint->sibling;
    }
}
