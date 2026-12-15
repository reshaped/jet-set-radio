#include "editor/editor_views.h"
#include "editor/editor3d.h"

void editor_reset_key_cursor(void)
{
    Editor3D *editor = (Editor3D *)find_task(TASK_EDITOR_CANVAS);

    if (editor) {
        switch (editor->mode) {
        case EDITOR_KEYS:
            if (!editor->alphabet) {
                editor->cursor = KEY_KANA;
            } else {
                editor->cursor = KEY_LATIN;
            }
            break;
        case EDITOR_BLEND:
            editor->cursor = BLEND_ADJUST;
            break;
        }
    }
}

/* loop unrolling is off from here to the file's end */
#pragma opt_unroll_loops off
void init_editor(Task *task)
{
    Editor3D *editor = (Editor3D *)task;
    unsigned i;

    editor->enabled = 0;
    editor->ready = 0;
    editor->alphabet = ALPHABET_LATIN;
    /* editor_open_keyboard reads size, count and key_index, which create_task
     * zeroed */
    editor_open_keyboard(editor);
    editor->count = 0;
    editor->selected = 0;
    editor->key_index = 0;
    editor->blend_index = 0;
    for (i = 0; i < EDITOR_LETTERS; i++) {
        EditorLetter *letter = &editor->letters[i];
        letter->blend_x = letter->blend_y = 0.0F;
        letter->shapes[0] = 0;
        letter->shapes[1] = 0;
        letter->shapes[2] = 0;
        letter->shapes[3] = 0;
        letter->shapes[4] = 0;
        letter->model = 0;
        letter->position.x = LETTER_SPACING * i;
        letter->position.y = letter->position.z = 0.0F;
        letter->rotation.x = letter->rotation.y = letter->rotation.z = 0;
        letter->scale.x = letter->scale.y = letter->scale.z = 0.0F;
    }

    editor->textures = 0;
    editor->texture_index = 0;
    editor->texture_task = create_font3d_texture(task, editor->texture_index);
    editor->model_task = 0;
    editor->lens = 0;
    editor->blend_x = editor->blend_y = 0.0F;
    editor->position.x = editor->position.y = editor->position.z = 0.0F;
    editor->rotation.x = editor->rotation.y = editor->rotation.z = 0;
    editor->scale.x = editor->scale.y = editor->scale.z = 0.0F;
    editor->camera_degrees = editor_camera_degrees[editor->lens];
}

void editor_open_keyboard(Editor3D *editor)
{
    EditorScreens screens = editor_initial_views;
    unsigned i;
#ifdef __MWERKS__
    unsigned offset;
#endif

    editor->mode = EDITOR_KEYS;
    /* the blend picker starts at the center of the tag's view. the original
     * reads the view at its byte offset, once for each field. the port
     * returns here for a size past 2, which has no view */
#ifdef __MWERKS__
    EDITOR_VIEW_OFFSET(offset, editor->size);
    editor->picker_x = *(float *)((char *)&screens.sizes[0].cx + offset);
    EDITOR_VIEW_OFFSET(offset, editor->size);
    editor->picker_y = *(float *)((char *)&screens.sizes[0].cy + offset);
#else
    if ((unsigned)editor->size >= 3) {
        return;
    }
    editor->picker_x = screens.sizes[editor->size].cx;
    editor->picker_y = screens.sizes[editor->size].cy;
#endif
    if (!editor->alphabet) {
        editor->cursor = KEY_KANA;
    } else {
        editor->cursor = KEY_LATIN;
    }
    editor->cursor_width = EDITOR_CURSOR_HIDDEN;

    for (i = 0; i < editor->count; i++) {
        EditorLetter *letter = &editor->letters[i];
        free_model(letter->model);
        letter->model = copy_model(letter->shapes[4]);
        letter->blend_x = letter->blend_y = 0.0F;
    }
    editor->selected = editor->key_index;
    editor->blend_index = 0;
    editor_reset_transform(editor);
    editor->preserve_layout = 0;
}

/* common subexpression elimination is off for editor_open_blend */
#pragma opt_common_subs off
void editor_open_blend(Editor3D *editor)
{
    unsigned i;

    editor->mode = EDITOR_BLEND;
    editor->selected = editor->blend_index;
    editor->cursor = BLEND_ADJUST;
    if (editor->count) {
        if (editor->selected < editor->count) {
            EditorLetter *letter =
                editor_letter_at(editor, editor->selected, 0);
            editor->picker_x =
                BLEND_PICKER_X + BLEND_PICKER_RADIUS * letter->blend_x;
            editor->picker_y =
                BLEND_PICKER_Y + BLEND_PICKER_RADIUS * letter->blend_y;
        } else {
            for (i = 0; i < editor->count; i++) {
                EditorLetter *letter = &editor->letters[i];
                letter->blend_x = editor->blend_x;
                letter->blend_y = editor->blend_y;
            }
            editor->picker_x =
                BLEND_PICKER_X + BLEND_PICKER_RADIUS * editor->blend_x;
            editor->picker_y =
                BLEND_PICKER_Y + BLEND_PICKER_RADIUS * editor->blend_y;
        }
    } else {
        editor->picker_x = BLEND_PICKER_X;
        editor->picker_y = BLEND_PICKER_Y;
    }
}
