#include "motion/math.h"
#include "editor/editor_draw_common.h"
#include "editor/editor_views.h"
#include "draw/rectangle.h"
#include "draw/texture_buffer.h"
#include "editor/editor3d.h"

void njSetAspect(float x, float y);
void njRenderTextureNum(unsigned index);

/* loop unrolling is off from here to the file's end */
#pragma opt_unroll_loops off
void destroy_editor(Task *task)
{
    unsigned i;

    for (i = 0; i < ((Editor3D *)task)->count; i++) {
        EditorLetter *letter = &((Editor3D *)task)->letters[i];
        unsigned j;

        for (j = 0; j < EDITOR_SHAPES; j++) {
            free_model(letter->shapes[j]);
        }
        free_model(letter->model);
    }
}

/* the five shapes' weights at blend point (x, y), which sum to 1. center gets
 * 1 - r, where r is the point's distance from (0, 0), capped at 1. the sign
 * of x picks left or right, and the sign of y up or down. the two share r in
 * the ratio |x| : |y| */
void editor_weights(float x, float y, float *left, float *up, float *right,
                    float *down, float *center)
{
    float length = njSqrt(x * x + y * y);
    float middle, factor;

    if (length >= 1.0F) {
        length = 1.0F;
    }
    middle = 1.0F - length;
    if (x < 0.0F) {
        if (y < 0.0F) {
            factor = 1.0F / (-x - y);
            *left = -x * factor * length;
            *up = -y * factor * length;
            *right = *down = 0.0F;
            *center = middle;
        } else if (y > 0.0F) {
            factor = 1.0F / (-x + y);
            *left = -x * factor * length;
            *up = *right = 0.0F;
            *down = y * factor * length;
            *center = middle;
        } else {
            *left = length;
            *up = *right = *down = 0.0F;
            *center = middle;
        }
    } else if (x > 0.0F) {
        if (y < 0.0F) {
            factor = 1.0F / (x - y);
            *left = *down = 0.0F;
            *up = -y * factor * length;
            *right = x * factor * length;
            *center = middle;
        } else if (y > 0.0F) {
            factor = 1.0F / (x + y);
            *left = *up = 0.0F;
            *right = x * factor * length;
            *down = y * factor * length;
            *center = middle;
        } else {
            *left = *up = *down = 0.0F;
            *right = length;
            *center = middle;
        }
    } else if (y < 0.0F) {
        *left = *right = *down = 0.0F;
        *up = length;
        *center = middle;
    } else if (y > 0.0F) {
        *left = *up = *right = 0.0F;
        *down = length;
        *center = middle;
    } else {
        *left = *up = *right = *down = 0.0F;
        *center = 1.0F;
    }
}

void editor_write_glyph(unsigned code, unsigned char *bytes)
{
    if (code < 256) {
        bytes[0] = code & 255;
        bytes[1] = 0;
    } else {
        bytes[0] = (code >> 8) & 255;
        bytes[1] = code & 255;
    }
}

void editor_capture(Editor3D *editor)
{
    RenderScreen full = editor_capture_screen;
    EditorScreens views = editor_capture_views;
    unsigned offset;

    njSetScreen(&full);
    draw_rectangle(0, 0, 640, 480, -32767, 0xff000000, NJD_FILL);
    EDITOR_VIEW_OFFSET(offset, editor->size);
    njSetScreen((RenderScreen *)((char *)views.sizes + offset));
#ifdef JGR_PAL50
    njSetAspect(1.0F, 480.0F / 544.0F);
#endif
    editor_draw_letters(editor, 0);
    njSetTexture(editor->target);
    njRenderTextureNum(CANVAS_LETTERS);
    mask_texture_buffer(editor->target, CANVAS_LETTERS);
#ifdef JGR_PAL50
    njSetAspect(1.0F, 1.0F);
#endif
    njSetScreen(&full);
}

/* common subexpression elimination is off for editor_center_letters */
#pragma opt_common_subs off
void editor_center_letters(Editor3D *editor)
{
    unsigned i;
    float previous_radius, x, radius, width;

    width = 0.0F;
    previous_radius = 0.0F;
    x = 0.0F;
    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];
        radius = 0.0F;

        if (letter->model && letter->model->mesh) {
            radius = letter->model->mesh->radius;
        }
        width += radius * 2.0F;
    }

    editor->position.x = 0.0F;
    editor->position.y = 0.0F;
    editor->position.z = 0.0F;
    width *= 0.5F;
    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];
        radius = 0.0F;

        if (letter->model && letter->model->mesh) {
            radius = letter->model->mesh->radius;
        }
        x += previous_radius + radius;
        letter->position.x = x - width;
        letter->position.y = 0.0F;
        letter->position.z = 0.0F;
        previous_radius = radius;
    }
    editor->saved_position = editor->position;
}
