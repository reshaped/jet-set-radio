#include "motion/angles.h"
#include "input/input.h"
#include "editor/editor3d.h"
#include "timing.h"

#ifdef __MWERKS__
#define LETTERS_OFFSET ((unsigned)&((Editor3D *)0)->letters)
#else
#include <stddef.h>
#define LETTERS_OFFSET offsetof(Editor3D, letters)
#endif

double pow(double base, double exponent);

void editor_reset_rotation(Editor3D *editor);

#define CLAMP_TO(dst, value, min, max)                                         \
    do {                                                                       \
        if ((value) < (min))                                                   \
            (dst) = (min);                                                     \
        else if ((value) > (max))                                              \
            (dst) = (max);                                                     \
        else                                                                   \
            (dst) = (value);                                                   \
    } while (0)

/* each axis of a letter's position in the tag, and of the tag's, stays from
 * -limit to limit */
#define POSITION_LIMIT_X 80
#define POSITION_LIMIT_Y 20
#define POSITION_LIMIT_Z 50

/* common subexpression elimination is off from here to the file's end, for
 * editor_position, editor_scale and editor_rotate */
#pragma opt_common_subs off
void editor_position(Editor3D *editor)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    unsigned short right = triggers[0].right;
    unsigned short left = triggers[0].left;

    if (editor->count) {
        float dx = length * njSin(angle) * (0.5F * MOTION_STEP);
        float dy = length * njCos(angle) * (0.5F * MOTION_STEP);
        float dz = (left / 255.0F - right / 255.0F) * (0.5F * MOTION_STEP);
        float x, y, z;

        if (editor->selected < editor->count) {
            EditorLetter *letter =
                editor_letter_at(editor, editor->selected, 0);

            /* the tag's scale applies to a letter's position. dividing by it
             * moves the letter as far as the same input moves the tag */
            float sx = pow(2.0F, editor->scale.x / GAME_TICKS_PER_SECOND);
            float sy = pow(2.0F, editor->scale.y / GAME_TICKS_PER_SECOND);
            float sz = pow(2.0F, editor->scale.z / GAME_TICKS_PER_SECOND);

            x = dx / sx + letter->position.x;
            y = dy / sy + letter->position.y;
            z = dz / sz + letter->position.z;
            CLAMP_TO(letter->position.x, x, -POSITION_LIMIT_X,
                     POSITION_LIMIT_X);
            CLAMP_TO(letter->position.y, y, -POSITION_LIMIT_Y,
                     POSITION_LIMIT_Y);
            CLAMP_TO(letter->position.z, z, -POSITION_LIMIT_Z,
                     POSITION_LIMIT_Z);
        } else if (editor->selected == editor->count) {
            x = editor->position.x + dx;
            y = editor->position.y + dy;
            z = editor->position.z + dz;
            CLAMP_TO(editor->position.x, x, -POSITION_LIMIT_X,
                     POSITION_LIMIT_X);
            CLAMP_TO(editor->position.y, y, -POSITION_LIMIT_Y,
                     POSITION_LIMIT_Y);
            CLAMP_TO(editor->position.z, z, -POSITION_LIMIT_Z,
                     POSITION_LIMIT_Z);
        }
    }
    editor_tools(editor);
    if (editor->reset_requested) {
        editor_center_letters(editor);
    } else if (editor->restore_requested) {
        if (editor->selected < editor->count) {
            editor_letter_at(editor, editor->selected, 0)->position =
                editor->saved_position;
        } else if (editor->selected == editor->count) {
            editor->position = editor->saved_position;
        }
    }
}

/* each scale stays from -SCALE_LIMIT to SCALE_LIMIT, a factor of 1/4 to 4.
 * the tag's may grow to TAG_SCALE_LIMIT, a factor of 16 */
#define SCALE_LIMIT (2 * GAME_TICKS_PER_SECOND)
#define TAG_SCALE_LIMIT (4 * GAME_TICKS_PER_SECOND)

void editor_scale(Editor3D *editor)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    unsigned short right = triggers[0].right;
    unsigned short left = triggers[0].left;

    if (editor->count) {
        float dx = length * njSin(angle) * MOTION_STEP;
        float dy = length * njCos(angle) * MOTION_STEP;
        float dz = (left / 255.0F - right / 255.0F) * MOTION_STEP;
        float x, y, z;

        if (editor->selected < editor->count) {
            EditorLetter *letter =
                editor_letter_at(editor, editor->selected, 0);

            x = letter->scale.x + dx;
            y = letter->scale.y + dy;
            z = letter->scale.z + dz;
            CLAMP_TO(letter->scale.x, x, -SCALE_LIMIT, SCALE_LIMIT);
            CLAMP_TO(letter->scale.y, y, -SCALE_LIMIT, SCALE_LIMIT);
            CLAMP_TO(letter->scale.z, z, -SCALE_LIMIT, SCALE_LIMIT);
        } else if (editor->selected == editor->count) {
            x = editor->scale.x + dx;
            y = editor->scale.y + dy;
            z = editor->scale.z + dz;
            CLAMP_TO(editor->scale.x, x, -SCALE_LIMIT, TAG_SCALE_LIMIT);
            CLAMP_TO(editor->scale.y, y, -SCALE_LIMIT, TAG_SCALE_LIMIT);
            CLAMP_TO(editor->scale.z, z, -SCALE_LIMIT, TAG_SCALE_LIMIT);
        }
    }
    editor_tools(editor);
    if (editor->reset_requested) {
        editor_fit_letters(editor);
    } else if (editor->restore_requested) {
        if (editor->selected < editor->count) {
            editor_letter_at(editor, editor->selected, 0)->scale =
                editor->saved_scale;
        } else if (editor->selected == editor->count) {
            editor->scale = editor->saved_scale;
        }
    }
}

void editor_rotate(Editor3D *editor)
{
    unsigned last, i;
#ifdef __MWERKS__
    unsigned long base;
#endif
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    unsigned short right = triggers[0].right;
    unsigned short left = triggers[0].left;
    int x, y, z;

    if (editor->count) {
        int dx = length * -njCos(angle) * MOTION_STEP * 65536.0F / 360.0F;
        int dy = length * njSin(angle) * MOTION_STEP * 65536.0F / 360.0F;
        int dz =
            (left / 255.0F - right / 255.0F) * MOTION_STEP * 65536.0F / 360.0F;

        if (editor->selected == editor->count) {
            x = editor->rotation.x + dx;
            y = editor->rotation.y + dy;
            z = editor->rotation.z + dz;
            editor->rotation.x = x;
            editor->rotation.y = y;
            editor->rotation.z = z;
        } else if (editor->selected != EDITOR_NO_SELECTION) {
            if (editor->selected == EDITOR_ROTATE_LETTERS) {
                i = 0;
                last = editor->count - 1;
            } else {
                i = last = editor->selected;
            }
            if (i <= last) {
#ifdef __MWERKS__
                /* base is letter i's address less LETTERS_OFFSET. (i << 3) +
                 * i, then << 3, is i * sizeof(EditorLetter), 72 */
                base = i << 3;
                base += i;
                base <<= 3;
                base += (unsigned long)editor;
#endif
                do {
#ifdef __MWERKS__
                    EditorLetter *letter =
                        (EditorLetter *)(base + LETTERS_OFFSET);
#else
                    EditorLetter *letter = &editor->letters[i];
#endif

                    x = letter->rotation.x + dx;
                    y = letter->rotation.y + dy;
                    z = letter->rotation.z + dz;
                    letter->rotation.x = x;
                    letter->rotation.y = y;
                    letter->rotation.z = z;
                    ++i;
#ifdef __MWERKS__
                    base += sizeof(EditorLetter);
#endif
                } while (i <= last);
            }
        }
    }
    editor_tools(editor);
    if (editor->reset_requested) {
        editor_reset_rotation(editor);
    } else if (editor->restore_requested) {
        if (editor->selected < editor->count) {
            EditorLetter *letter =
                editor_letter_at(editor, editor->selected, 0);

            letter->rotation.x = editor->saved_rotation.x;
            letter->rotation.y = editor->saved_rotation.y;
            letter->rotation.z = editor->saved_rotation.z;
        } else if (editor->selected == editor->count || !editor->count) {
            editor->rotation.x = editor->saved_rotation.x;
            editor->rotation.y = editor->saved_rotation.y;
            editor->rotation.z = editor->saved_rotation.z;
        } else if (editor->selected == EDITOR_ROTATE_LETTERS) {
            /* @bug TOOL_ALL_ROTATIONS saved letters[1]'s rotation, so the undo
             * is measured on letters[1]. a one-letter tag's letters[1] lies
             * past count and never turns, so the undo leaves letter 0
             * turned */
            EditorLetter *letter = &editor->letters[1];
            int dx = letter->rotation.x - editor->saved_rotation.x;
            int dy = letter->rotation.y - editor->saved_rotation.y;
            int dz = letter->rotation.z - editor->saved_rotation.z;
            unsigned i;

            for (i = 0; i < editor->count; i++) {
                letter = &editor->letters[i];
                letter->rotation.x -= dx;
                letter->rotation.y -= dy;
                letter->rotation.z -= dz;
            }
        }
    }
}
