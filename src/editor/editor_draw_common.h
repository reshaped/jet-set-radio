#ifndef JGR_EDITOR_DRAW_COMMON_H
#define JGR_EDITOR_DRAW_COMMON_H

#include "editor/editor2d.h"
#include "draw/ninja_state.h"
#include "editor/editor3d.h"
#include "draw/chunk_light.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "editor/editor_views.h"
#include "draw/texture_buffer.h"
#include "draw/rectangle.h"

/* each canvas layer's draw depth. CANVAS_WORK's is 0, which tells the loops
 * over every layer to skip it */
extern float preview_depth[4];

/* the panels' colors, ARGB. SELECTED_COLOR marks the choice under the cursor
 * and UNSELECTED_COLOR the others. DISABLED_COLOR grays a choice closed for
 * now. OUTLINE_COLOR rings a view of the tag or the canvas */
#define SELECTED_COLOR 0xff00dc00
#define UNSELECTED_COLOR 0xff00003c
#define DISABLED_COLOR 0xff969696
#define OUTLINE_COLOR 0xff787878

/* the tag's place in front of the editor's camera, on z */
#define TAG_Z (-50)

/* the marker_flags bit that has editor_draw_letters mark the selected letter */
#define DRAW_MARKER 1
/* draw the tag under the editor's camera */
void editor_draw_letters(Editor3D *editor, int marker_flags);
/* draw the selected letter's model alone, without the tag's or its own
 * transform */
void editor_draw_selected(Editor3D *editor);
/* draw the target's paint layers at the tag's preview place, outlined in
 * gray */
void editor_draw_target(Editor3D *editor);

static inline void editor_set_material(Editor3D *editor, NinjaMaterial *mat)
{
    if (editor->textures) {
        njControl3D(0);
        njSetTexture(editor->textures);
    } else {
        njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
        mat->alpha = 1;
        mat->red = 1;
        mat->green = 1;
        mat->blue = 1;
        set_constant_material(mat);
    }
}

static inline void editor_set_light(Vec3 *input, Vec3 *light)
{
    input->x = 0;
    input->y = 0;
    input->z = -1;
    njCalcVector(0, input, light);
    set_chunk_light_direction(light->x, light->y, light->z);
    set_chunk_light_intensity(1, 0.5F);
    set_chunk_light_colors(-1, 0xff808080);
}

#endif
