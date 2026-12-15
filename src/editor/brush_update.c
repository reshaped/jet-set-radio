#include "editor/editor_message.h"
#include "timing.h"
#include "motion/angles.h"
#include "ninja_memory.h"
#include "editor/editor2d.h"
#include "editor/editor_menu.h"
#include "input/input.h"

void reset_brush_mode(void)
{
    Editor2D *editor = (Editor2D *)find_task(TASK_EDITOR_BRUSH);
    if (editor) {
        editor->mode = BRUSH_TOOLS;
        editor->cursor = BRUSH_TOOL_PAINT;
    }
}

void init_brush(Task *task)
{
    Editor2D *editor = (Editor2D *)task;
    editor->mode = BRUSH_TOOLS;
    editor->layer = 0;
    editor->work_layer = editor->layer;
    /* the brush starts at the window's center, BRUSH_VIEW_X and BRUSH_VIEW_Y */
    editor->x = 320.0F;
    editor->y = 192.0F;
    editor->speed = (BRUSH_SPEED / GAME_TICKS_PER_SECOND);
    editor->stroke = STROKE_NONE;
    editor->cursor = BRUSH_TOOL_PAINT;
    editor->enabled = 0;
    editor->point_count = 0;
    editor->palette_cursor = BRUSH_COLOR_FIRST;
    editor->color =
        editor_brush_color(editor->palette_cursor - BRUSH_COLOR_FIRST);
    editor->zoom = 0;
    editor->blink = 0.0F;
    editor->sound = 0;
}

void editor_open_brush_exit(Editor2D *editor)
{
    editor->previous_mode = editor->mode;
    editor->mode = BRUSH_EXIT;
    editor->choice = EDITOR_NO;
}

void update_brush(Task *task)
{
    Task *owner = find_task(TASK_GARAGE);
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    Editor2D *editor = (Editor2D *)task;

    if (menu && editor->enabled) {
        editor->canvas = menu->target;
        editor->size = menu->size;
        if (editor->canvas) {
            int x_start = menu->x_start;
            editor->stroke = STROKE_IDLE;
            switch (editor->mode) {
            case BRUSH_PAINT:
            case BRUSH_ERASE:
                editor_latch_x_start();
                editor_move_brush(editor);
                editor_brush_controls(editor);
                break;
            case BRUSH_EXIT:
                editor_brush_exit(editor);
                break;
            default:
                editor_latch_x_start();
                editor_brush_controls(editor);
                break;
            }

            if (editor->mode != BRUSH_EXIT && menu->x_start == x_start &&
                (buttons[0].pressed & PAD_START)) {
                editor_open_brush_exit(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            }
            if (editor->stroke == STROKE_PAINT) {
                if (!editor->sound) {
                    /* the original assumes a garage task. the port plays the
                     * stroke without a parent when there is none */
#ifdef NONMATCHING
                    editor->sound = play_effect(
                        EFFECT_POSITIONAL, owner ? owner->parent : 0, 0,
                        BANK_GARAGE, GARAGE_SOUND_PAINT, -1);
#else
                    editor->sound =
                        play_effect(EFFECT_POSITIONAL, owner->parent, 0,
                                    BANK_GARAGE, GARAGE_SOUND_PAINT, -1);
#endif
                }
            } else if (editor->sound) {
                delete_task(&editor->sound->task);
                editor->sound = 0;
            }
        }
    }
    editor->blink += 1.0F;
    if (editor->blink >= GAME_TICKS_PER_SECOND) {
        editor->blink = 0.0F;
    }
}

float njRoundOff(float value);

void editor_move_brush(Editor2D *editor)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    unsigned short right = triggers[0].right;
    unsigned short left = triggers[0].left;
    BrushPoint *point = &editor->point;

    editor->speed =
        (BRUSH_SPEED / GAME_TICKS_PER_SECOND) / editor_zoom[editor->zoom];
    editor->x += length * njSin(angle) * editor->speed;
    if (editor->x <= preview_x[editor->size]) {
        editor->x = preview_x[editor->size];
    } else if (editor->x >=
               preview_x[editor->size] + preview_width[editor->size]) {
        editor->x = preview_x[editor->size] + preview_width[editor->size];
    }

    editor->y -= length * njCos(angle) * editor->speed;
    if (editor->y <= preview_y[editor->size]) {
        editor->y = preview_y[editor->size];
    } else if (editor->y >=
               preview_y[editor->size] + preview_height[editor->size]) {
        editor->y = preview_y[editor->size] + preview_height[editor->size];
    }

    njMemCopy(&editor->previous, &editor->point, sizeof(BrushPoint));
    point->x = editor->x - preview_x[editor->size];
    point->y = editor->y - preview_y[editor->size];
    point->color = editor->color;
    /* njRoundOff truncates, so a trigger from 1 to 255 makes mask 0 to 3.
     * the right trigger's square is 4 to 15 pixels wide, and the left's 1
     * to 4 */
    if (right) {
        float pressure = right / 256.0F;
        point->radius = (njRoundOff(pressure * 12.0F) + 4.0F) * 0.5F;
        point->mask = njRoundOff(pressure * 4.0F);
        if (editor->mode == BRUSH_ERASE) {
            editor->stroke = STROKE_ERASE;
        } else {
            editor->stroke = STROKE_PAINT;
        }
        if (editor->point_count < STROKE_POINTS) {
            editor->point_count++;
        }
    } else if (left) {
        float pressure = left / 256.0F;
        point->radius = (njRoundOff(pressure * 4.0F) + 1.0F) * 0.5F;
        point->mask = njRoundOff(pressure * 4.0F);
        if (editor->mode == BRUSH_ERASE) {
            editor->stroke = STROKE_ERASE;
        } else {
            editor->stroke = STROKE_PAINT;
        }
        if (editor->point_count < STROKE_POINTS) {
            editor->point_count++;
        }
    } else {
        editor->point_count = 0;
    }
    if (buttons[0].pressed & PAD_Y) {
        editor->stroke = STROKE_UNDO;
        editor->point_count = 0;
    }
}
