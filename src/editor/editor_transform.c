#include "timing.h"
#include "runtime.h"
#include "editor/editor_draw_common.h"
#include "draw/sprite_quad.h"

double log(double value);

/* editor_default_screen's center, which projected offsets are taken from */
#define SCREEN_CENTER_X 320.0F
#define SCREEN_CENTER_Y 240.0F
/* the share of the canvas the fitted tag spans, four fifths */
#define FIT_SHARE 0.8F

/* common subexpression elimination is off from here to the file's end */
#pragma opt_common_subs off
void editor_fit_letters(Editor3D *editor)
{
    unsigned i;

    if (editor->count) {
        RenderScreen screen = editor_default_screen;
        Camera camera;
        Vec3 bounds;
        SpritePoint projected;
        float radius, height, width;
        float sx, sy, scale;

        width = 0.0F;
        height = 0.0F;
        for (i = 0; i < editor->count; i++) {
            EditorLetter *letter = &editor->letters[i];

            radius = 0.0F;
            if (letter->model && letter->model->mesh) {
                radius = letter->model->mesh->radius;
                height = height > radius ? height : radius;
            }
            width += radius;
        }

        njSetScreen(&screen);
        njPushMatrixEx();
        njUnitMatrix(0);
        njInitCamera(&camera);
        njSetCameraAngle(&camera,
                         (int)(editor->camera_degrees * 65536.0F / 360.0F));
        njSetCamera(&camera);
        njPushMatrixEx();
        njTranslate(0, 0, 0, TAG_Z);
        bounds.x = width;
        bounds.y = height;
        bounds.z = 0.0F;
        njProjectScreen(0, &bounds, &projected);
        njPopMatrixEx();

        /* where the original divides by a zero offset, the port leaves that
         * axis out */
#ifdef NONMATCHING
        {
            float dx = (float)fabs(projected.x + -SCREEN_CENTER_X);
            float dy = (float)fabs(projected.y + -SCREEN_CENTER_Y);
            if (dx > 0.0F && dy > 0.0F) {
                sx = (preview_width[editor->size] * 0.5F / dx) * FIT_SHARE;
                sy = (preview_height[editor->size] * 0.5F / dy) * FIT_SHARE;
                scale = sy > sx ? sx : sy;
            } else if (dx > 0.0F) {
                scale = (preview_width[editor->size] * 0.5F / dx) * FIT_SHARE;
            } else if (dy > 0.0F) {
                scale = (preview_height[editor->size] * 0.5F / dy) * FIT_SHARE;
            } else {
                scale = 1.0F;
            }
        }
#else
        sx = (preview_width[editor->size] * 0.5F /
              fabs(projected.x + -SCREEN_CENTER_X)) *
             FIT_SHARE;
        sy = (preview_height[editor->size] * 0.5F /
              fabs(projected.y + -SCREEN_CENTER_Y)) *
             FIT_SHARE;
        scale = sy > sx ? sx : sy;
#endif
        editor->scale.x = editor->scale.y = editor->scale.z =
            log(scale) / log(2.0F) * GAME_TICKS_PER_SECOND;
        for (i = 0; i < editor->count; i++) {
            EditorLetter *letter = &editor->letters[i];

            letter->scale.x = 0.0F;
            letter->scale.y = 0.0F;
            letter->scale.z = 0.0F;
        }
    } else {
        editor->scale.x = editor->scale.y = editor->scale.z = 0.0F;
    }
    editor->saved_scale = editor->scale;
}

/* the original keeps this static, so callers in other files link to its
 * address. config/1ST_READ.symbols and its eu and jp copies give that
 * address. the port links them by name */
#ifdef NONMATCHING
void editor_reset_rotation(Editor3D *editor)
#else
static void editor_reset_rotation(Editor3D *editor)
#endif
{
    unsigned i;

    editor->rotation.x = 0;
    editor->rotation.y = 0;
    editor->rotation.z = 0;
    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];

        letter->rotation.x = 0;
        letter->rotation.y = 0;
        letter->rotation.z = 0;
    }
    editor->saved_rotation.x = editor->rotation.x;
    editor->saved_rotation.y = editor->rotation.y;
    editor->saved_rotation.z = editor->rotation.z;
}

void editor_reset_transform(Editor3D *editor)
{
    editor->lens = 0;
    editor->camera_degrees = editor_camera_degrees[editor->lens];
    editor_center_letters(editor);
    editor_reset_rotation(editor);
    editor_fit_letters(editor);
}
