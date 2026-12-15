#include "motion/math.h"
#include "timing.h"
#include "motion/angles.h"
#include "input/input.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"
#include "system/member_offset.h"
#include "task/stack.h"

void editor_open_tools(Editor3D *editor);

#ifdef __MWERKS__
/* CodeWarrior inlines calls up to 8 deep from here to the file's end */
#pragma inline_depth(8)

/* editor_weights's type without its last parameter, center. SH passes left to
 * down in R4 to R7, and center on the stack. the original pushes center
 * itself, with push_center, then calls through this type */
typedef void (*WeightsCall)(float, float, float *, float *, float *, float *);

static inline WeightsCall weights_call(void)
{
    register WeightsCall fn;
    /* clang-format off */
    asm { MOV.L editor_weights, fn }
    /* clang-format on */
    return fn;
}

static inline void push_center(register float *center)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L center, @-R15
        .set reorder
    }
    /* clang-format on */
}

/* CodeWarrior addresses locals from R15, which push_center moves down a word.
 * until the pop, a local's address comes out a word low. WEIGHT_SLOT(weight)
 * adds the word back */
#define WEIGHT_SLOT(weight) (&(weight) + 1)

/* common subexpression elimination is off for editor_blend */
#pragma opt_common_subs off
#endif

static inline unsigned letter_displacement(void)
{
#ifdef __MWERKS__
    /* the original loads the offset from the pool through R3 */
    enum { offset = MEMBER_OFFSET(Editor3D, letters) };
    register unsigned displacement;
    /* clang-format off */
    asm {
        MOV.L offset, R3
        MOV R3, displacement
    }
    /* clang-format on */
    return displacement;
#else
    return MEMBER_OFFSET(Editor3D, letters);
#endif
}

/* the unsigned at offset in editor. the loops below read count through it,
 * holding count's offset in a local. the plain spelling is editor->count */
static inline unsigned letter_count(Editor3D *editor, unsigned offset)
{
    return *(unsigned *)((char *)editor + offset);
}

/* take the blend panel's input. unless nothing is selected, it remakes every
 * letter's model. a model mixes the center shape, shapes[4], with the two on
 * its blend point's side, by editor_weights. shapes[0] and [2] lie left and
 * right, and [1] and [3] up and down */
void editor_blend(Editor3D *editor)
{
    int angle;
    unsigned previous = editor->selected;
    int cursor;
    EditorLetter *letter;
    char *base;
    unsigned count_offset;
    unsigned i, i_all;
    char *base_all;
    unsigned count_offset_all;
    unsigned letters_offset;

    if (editor->cursor >= BLEND_ALL && editor->cursor != BLEND_RESET) {
        float length, x, y, distance;
        angle = sticks[0].angle;
        length = sticks[0].length;

        editor->picker_x += length * njSin(angle) * (4.0F * MOTION_STEP);
        editor->picker_y -= length * njCos(angle) * (4.0F * MOTION_STEP);
        x = editor->picker_x + -BLEND_PICKER_X;
        y = editor->picker_y + -BLEND_PICKER_Y;
        distance = njSqrt(x * x + y * y);
        if (distance > BLEND_PICKER_RADIUS) {
            editor->picker_x =
                x * BLEND_PICKER_RADIUS / distance + BLEND_PICKER_X;
            editor->picker_y =
                y * BLEND_PICKER_RADIUS / distance + BLEND_PICKER_Y;
        }
    }

    if ((buttons[0].pressed & PAD_LEFT) || editor_direction_repeats(PAD_LEFT)) {
        cursor = editor->cursor;
        if (cursor > BLEND_ADJUST && cursor <= BLEND_TOOLS) {
            editor->cursor = cursor - 1;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor > BLEND_ALL && cursor < BLEND_RESET) {
            editor->cursor--;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor == BLEND_RESET) {
            editor->cursor = editor->count + BLEND_ALL;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_direction_repeats(PAD_RIGHT)) {
        if (editor->cursor < BLEND_TOOLS) {
            editor->cursor++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (editor->cursor >= BLEND_ALL &&
                   editor->cursor < BLEND_RESET) {
            if ((unsigned)editor->cursor < editor->count + BLEND_ALL) {
                editor->cursor++;
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            } else {
                editor->cursor = BLEND_RESET;
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            }
        }
    }

    if (buttons[0].pressed & PAD_A) {
        switch (editor->cursor) {
        case BLEND_ADJUST:
            editor_select_blend_cursor(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case BLEND_BRUSH:
            editor_capture(editor);
            editor_set_menu_mode(EDITOR_MENU_BRUSH);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case BLEND_BACK:
            editor_open_confirm(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            return;
        case BLEND_TOOLS:
            editor->blend_index = editor->selected;
            editor_open_tools(editor);
            editor->cursor = TOOL_MOVE;
            editor->preserve_layout = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case BLEND_RESET:
            editor->reset_requested = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        default:
            editor->cursor = BLEND_ADJUST;
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        cursor = editor->cursor;
        if (cursor == BLEND_BACK) {
            editor_open_confirm(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            return;
        } else if (cursor >= BLEND_ALL) {
            editor->cursor = BLEND_ADJUST;
        } else {
            editor->cursor = BLEND_BACK;
        }
    }

    cursor = editor->cursor;
    switch (cursor) {
    case BLEND_ADJUST:
        set_tool_cursor(editor, BLEND_ADJUST_X, 0, EDITOR_CURSOR_WIDE);
        break;
    case BLEND_BRUSH:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_WIDE);
        break;
    case BLEND_BACK:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case BLEND_TOOLS:
        set_tool_cursor(editor, BUTTON_PITCH, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case BLEND_ALL:
        editor->selected = editor->count;
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_HIDDEN);
        break;
    case BLEND_RESET:
        if (editor->reset_requested) {
            editor->selected = editor->count;
        } else {
            editor->selected = EDITOR_NO_SELECTION;
        }
        set_tool_cursor(editor, BUTTON_PITCH, RESET_Y, EDITOR_CURSOR_MEDIUM);
        break;
    default:
        if (cursor >= BLEND_FIRST_LETTER && cursor < BLEND_RESET) {
            editor->selected = cursor - BLEND_FIRST_LETTER;
        }
        editor->cursor_width = EDITOR_CURSOR_HIDDEN;
        break;
    }
    if (editor->selected == EDITOR_NO_SELECTION) {
        return;
    }

    if (editor->count == editor->selected) {
        if (editor->reset_requested) {
            editor->picker_x = BLEND_PICKER_X;
            editor->picker_y = BLEND_PICKER_Y;
        } else if (editor->selected != previous) {
            editor->picker_x =
                editor->blend_x * BLEND_PICKER_RADIUS + BLEND_PICKER_X;
            editor->picker_y =
                editor->blend_y * BLEND_PICKER_RADIUS + BLEND_PICKER_Y;
        }
        editor->blend_x =
            (editor->picker_x + -BLEND_PICKER_X) * BLEND_PICKER_SCALE;
        editor->blend_y =
            (editor->picker_y + -BLEND_PICKER_Y) * BLEND_PICKER_SCALE;
        base_all = (char *)editor;
        count_offset_all = MEMBER_OFFSET(Editor3D, count);
        letters_offset = letter_displacement();
        for (i_all = 0; i_all < letter_count(editor, count_offset_all);
             base_all += sizeof(EditorLetter), i_all++) {
            EditorLetter *letter_all =
                (EditorLetter *)(base_all + letters_offset);
            letter_all->blend_x =
                (editor->picker_x + -BLEND_PICKER_X) * BLEND_PICKER_SCALE;
            letter_all->blend_y =
                (editor->picker_y + -BLEND_PICKER_Y) * BLEND_PICKER_SCALE;
        }
    } else {
        EditorLetter *selected = editor_letter_at(editor, editor->selected, 0);
        if (editor->selected != previous) {
            editor->picker_x =
                selected->blend_x * BLEND_PICKER_RADIUS + BLEND_PICKER_X;
            editor->picker_y =
                selected->blend_y * BLEND_PICKER_RADIUS + BLEND_PICKER_Y;
        }
        selected->blend_x =
            (editor->picker_x + -BLEND_PICKER_X) * BLEND_PICKER_SCALE;
        selected->blend_y =
            (editor->picker_y + -BLEND_PICKER_Y) * BLEND_PICKER_SCALE;
    }

    base = (char *)editor;
    count_offset = MEMBER_OFFSET(Editor3D, count);
    for (i = 0; i < letter_count(editor, count_offset);
         base += sizeof(EditorLetter), i++) {
        float left, up, right, down, center;
        Model *horizontal, *vertical;
        float wx, wy;

        letter = (EditorLetter *)(base + MEMBER_OFFSET(Editor3D, letters));
        free_model(letter->model);
#ifdef __MWERKS__
        push_center(&center);
        weights_call()(letter->blend_x, letter->blend_y, WEIGHT_SLOT(left),
                       WEIGHT_SLOT(up), WEIGHT_SLOT(right), WEIGHT_SLOT(down));
        pop_argument();
#else
        editor_weights(letter->blend_x, letter->blend_y, &left, &up, &right,
                       &down, &center);
#endif
        if (letter->blend_x < 0) {
            if (letter->blend_y < 0) {
                horizontal = letter->shapes[0];
                vertical = letter->shapes[1];
                wx = left;
                wy = up;
            } else {
                horizontal = letter->shapes[0];
                vertical = letter->shapes[3];
                wx = left;
                wy = down;
            }
        } else if (letter->blend_y < 0) {
            horizontal = letter->shapes[2];
            vertical = letter->shapes[1];
            wx = right;
            wy = up;
        } else {
            horizontal = letter->shapes[2];
            vertical = letter->shapes[3];
            wx = right;
            wy = down;
        }
        letter->model = blend_models(horizontal, vertical, letter->shapes[4],
                                     wx, wy, center);
    }
    if (!editor->preserve_layout) {
        editor_center_letters(editor);
        editor_fit_letters(editor);
    }
}
