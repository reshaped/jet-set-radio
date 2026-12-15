#include "editor/editor_draw_common.h"
#include "draw/material.h"

/* common subexpression elimination is off for editor_draw_selected */
#pragma opt_common_subs off
void editor_draw_selected(Editor3D *editor)
{
    Camera camera;
    Vec3 input, light;
    NinjaMaterial mat;

    editor_set_material(editor, &mat);
    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(&camera);
    njSetCamera(&camera);
    njPushMatrixEx();
    njTranslate(0, 0, 0, TAG_Z);
    editor_set_light(&input, &light);
    if (editor->selected < editor->count) {
        EditorLetter *letter = editor_letter_at(editor, editor->selected, 0);

        njPushMatrixEx();
        draw_toon_object(letter->model);
        njPopMatrixEx();
    }
    njPopMatrixEx();
    njPopMatrixEx();
    njControl3D(0);
}

/* common subexpression elimination is back on, and loop unrolling off, for
 * editor_draw_target */
#pragma opt_common_subs on
#pragma opt_unroll_loops off
void editor_draw_target(Editor3D *editor)
{
    unsigned i;
    for (i = 0; i < PAINT_LAYERS; i++) {
        float depth = preview_depth[i];
        njControl3D(0);
        draw_texture_buffer(editor->target, i, preview_x[editor->size],
                            preview_y[editor->size], depth, 32);
    }
    draw_rectangle(preview_x[editor->size], preview_y[editor->size],
                   preview_x[editor->size] + preview_width[editor->size],
                   preview_y[editor->size] + preview_height[editor->size], -1,
                   OUTLINE_COLOR, 0);
}
