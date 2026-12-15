#include "editor/editor_message.h"
#include "editor/editor_draw_ui.h"
#include "editor/editor_menu.h"
#include "editor/editor_save.h"
#include "menu/garage_menu.h"

void editor_draw_save_prompt(EditorSave *save);
void editor_draw_save_error(EditorSave *save);

/* draw_rectangle's attributes for a see-through fill */
#define TRANSLUCENT_FILL (NJD_FILL | NJD_TRANSPARENT)

void draw_editor_save(Task *task)
{
    EditorSave *save = (EditorSave *)task;
    GarageMenu *garage = (GarageMenu *)find_task(TASK_GARAGE);
    if (!save->dialog && (!garage || garage->selection != GARAGE_LEAVE)) {
        if (save->bytes > 0) {
            editor_draw_save_prompt(save);
        } else {
            editor_draw_save_error(save);
        }
    }
}

static inline void preview_layers(EditorSave *save)
{
    unsigned i;
    if (save->target) {
        for (i = 0; i < CANVAS_COUNT; ++i) {
            float depth = preview_depth[i];
            if (depth != 0.0F) {
                njControl3D(0);
                draw_texture_buffer(save->target, i, preview_x[save->size],
                                    preview_y[save->size], depth, 32);
            }
        }
    }
}

static inline void preview_rect(EditorSave *save, float depth, unsigned color,
                                unsigned flags)
{
    draw_rectangle(preview_x[save->size], preview_y[save->size],
                   preview_x[save->size] + preview_width[save->size],
                   preview_y[save->size] + preview_height[save->size], depth,
                   color, flags);
}

void editor_draw_save_prompt(EditorSave *save)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    EditorMessage lines;
    int width;

    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767);
    if (menu && menu->mode == EDITOR_MENU_SAVE_BRUSH) {
        DRAW_EDITOR_SPRITES(editor_brush_frame, 0, 0, -32766);
    } else {
        DRAW_EDITOR_SPRITES(editor_tools_frame, 0, 0, -32766);
    }
    set_text_font(0);
    width = plain_full_width(EDITOR_LABEL(LABEL_SAVE_TITLE)) / 2;
    draw_plain_text(TITLE_X - width, TITLE_Y, -2,
                    EDITOR_LABEL(LABEL_SAVE_TITLE));
    lines[0] = editor_message_label(LABEL_SAVE_LINES);
    lines[1] = editor_message_label(LABEL_SAVE_LINES + 1);
    lines[2] = editor_message_label(LABEL_SAVE_LINES + 2);
    lines[3] = editor_message_label(LABEL_SAVE_LINES + 3);
    lines[4] = 0;
    lines[5] = 0;
    switch (save->choice) {
    case EDITOR_YES:
        editor_draw_message(lines, MESSAGE_LEFT);
        break;
    case EDITOR_NO:
        editor_draw_message(lines, MESSAGE_RIGHT);
        break;
    }
    preview_layers(save);
    preview_rect(save, -1, OUTLINE_COLOR, 0);
}

void editor_draw_save_error(EditorSave *save)
{
    EditorMessage lines;
    const char *title;
    int width;

    DRAW_EDITOR_SPRITES_LOCAL(editor_background, 0, 0, -32767);
    DRAW_EDITOR_SPRITES(editor_dialog_frame, 0, 0, -32766);
    set_text_font(0);
    title = EDITOR_LABEL(LABEL_ERROR_TITLE);
    width = plain_full_width(title) / 2;
    title = EDITOR_LABEL(LABEL_ERROR_TITLE);
    draw_plain_text(TITLE_X - width, TITLE_Y, -2, title);

    lines[0] = editor_message_label(LABEL_ERROR_LINES);
    lines[1] = editor_message_label(LABEL_ERROR_LINES + 1);
    lines[2] = editor_message_label(LABEL_ERROR_LINES + 2);
    lines[3] = editor_message_label(LABEL_ERROR_LINES + 3);
    lines[5] = lines[4] = 0;
    editor_draw_message(lines, MESSAGE_OK);

    preview_layers(save);
    preview_rect(save, -2, 0x80808080, TRANSLUCENT_FILL);
    preview_rect(save, -1, OUTLINE_COLOR, 0);
}
