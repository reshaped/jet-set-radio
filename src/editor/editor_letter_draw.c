#include "timing.h"
#include "archives/buffers.h"
#include "draw/ninja_state.h"
#include "editor/editor_draw_common.h"
#include "draw/material.h"
#include "draw/matrix.h"

double pow(double base, double exponent);

/* set up a camera with a view angle of editor->camera_degrees, and the tag at
 * TAG_Z in front of it. this pushes two matrices, which the caller pops */
static inline void editor_camera(Editor3D *editor, Camera *camera)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(camera);
    njSetCameraAngle(camera, (int)(editor->camera_degrees * 65536.0F / 360.0F));
    njSetCamera(camera);
    njPushMatrixEx();
    njTranslate(0, 0, 0, TAG_Z);
}

static inline void transform_word(Editor3D *editor, int scaled)
{
    float x, y, z;
    njCnkSetSimpleLightColor(1, 1, 1);
    njCnkSetSimpleLight(0, 0, -1);
    njCnkSetSimpleLightIntensity(1, 0.5F);
    if (scaled) {
        x = editor->position.x;
        y = editor->position.y;
        z = editor->position.z;
        njTranslate(0, x, y, z);
    } else {
        njTranslate(0, editor->position.x, editor->position.y,
                    editor->position.z);
    }
    njRotateXYZ(0, editor->rotation.x, editor->rotation.y, editor->rotation.z);
    x = pow(2.0F, editor->scale.x / GAME_TICKS_PER_SECOND);
    y = pow(2.0F, editor->scale.y / GAME_TICKS_PER_SECOND);
    z = pow(2.0F, editor->scale.z / GAME_TICKS_PER_SECOND);
    njScale(0, x, y, z);
}

static inline void draw_letter(EditorLetter *letter)
{
    float x, y, z;
    njPushMatrixEx();
    njTranslate(0, letter->position.x, letter->position.y, letter->position.z);
    njRotateXYZ(0, letter->rotation.x, letter->rotation.y, letter->rotation.z);
    x = pow(2.0F, letter->scale.x / GAME_TICKS_PER_SECOND);
    y = pow(2.0F, letter->scale.y / GAME_TICKS_PER_SECOND);
    z = pow(2.0F, letter->scale.z / GAME_TICKS_PER_SECOND);
    njScale(0, x, y, z);
    draw_toon_object(letter->model);
    njPopMatrixEx();
}

static inline void draw_marker(EditorLetter *letter)
{
    Model *marker = *(Model **)markedit_buffer;
    float x, y, z;

    njPushMatrixEx();
    njTranslate(0, letter->position.x, letter->position.y, letter->position.z);
    njRotateXYZ(0, letter->rotation.x, letter->rotation.y, letter->rotation.z);
    x = pow(2.0F, letter->scale.x / GAME_TICKS_PER_SECOND) * 0.25F;
    y = pow(2.0F, letter->scale.y / GAME_TICKS_PER_SECOND) * 0.25F;
    z = pow(2.0F, letter->scale.z / GAME_TICKS_PER_SECOND) * 0.25F;
    njScale(0, x, y, z);
    njCnkSimpleDrawObject(marker);
    njPopMatrixEx();
}

/* common subexpression elimination is off from here to the file's end */
#pragma opt_common_subs off
void editor_draw_letters(Editor3D *editor, int marker_flags)
{
    Camera camera;
    Vec3 input, light;
    NinjaMaterial mat;
    unsigned i;

    editor_set_material(editor, &mat);
    editor_camera(editor, &camera);
    editor_set_light(&input, &light);
    transform_word(editor, 0);
    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];
        if (letter->model) {
            draw_letter(letter);
        }
    }
    if (editor->selected < editor->count && (marker_flags & DRAW_MARKER)) {
        draw_marker(editor_letter_at(editor, editor->selected, 0));
    }
    njPopMatrixEx();
    njPopMatrixEx();
    njControl3D(0);
}

void editor_draw_scaled_letters(Editor3D *editor, int marker_flags, float scale)
{
    Camera camera;
    Vec3 input, light;
    NinjaMaterial mat;
    unsigned i;

    editor_set_material(editor, &mat);
    editor_camera(editor, &camera);
    njScale(0, scale, scale, 1);
    editor_set_light(&input, &light);
    transform_word(editor, 1);
    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];
        draw_letter(letter);
    }
    if (editor->selected < editor->count && (marker_flags & DRAW_MARKER)) {
        draw_marker(editor_letter_at(editor, editor->selected, 0));
    }
    njPopMatrixEx();
    njPopMatrixEx();
    njControl3D(0);
}

void editor_draw_cursor(Editor3D *editor)
{
    Camera camera;
    Vec3 position;
    Model *marker;
    unsigned selected;
    int rx, ry, rz;
    float x, y, z;

    editor_camera(editor, &camera);
    transform_word(editor, 0);
    selected = editor->selected;
    marker = *(Model **)markedit_buffer;
    if (editor->count) {
        if (selected < editor->count) {
            EditorLetter *letter = editor_letter_at(editor, selected, 0);
            position = letter->position;
            rx = letter->rotation.x;
            ry = letter->rotation.y;
            rz = letter->rotation.z;
            x = pow(2.0F, letter->scale.x / GAME_TICKS_PER_SECOND) * 0.25F;
            y = pow(2.0F, letter->scale.y / GAME_TICKS_PER_SECOND) * 0.25F;
            z = pow(2.0F, letter->scale.z / GAME_TICKS_PER_SECOND) * 0.25F;
        } else {
            EditorLetter *letter = editor_letter_at(editor, selected, -1);
            position.x = letter->position.x + LETTER_SPACING;
            position.y = position.z = 0;
            rx = ry = rz = 0;
            x = y = z = 0.25F;
        }
        njPushMatrixEx();
        njTranslate(0, position.x, position.y, position.z);
        njRotateXYZ(0, rx, ry, rz);
        njScale(0, x * 0.8F, y * 0.8F, z * 0.8F);
        njCnkSimpleDrawObject(marker);
        njPopMatrixEx();
    }
    njPopMatrixEx();
    njPopMatrixEx();
    njControl3D(0);
}
