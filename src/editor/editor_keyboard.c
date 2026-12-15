#include "input/input.h"
#include "game.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "hud/font3d.h"
#include "sound/playback.h"
#include "system/member_offset.h"

enum EditorKeyCode {
    /* the cursor never rests on these. a move skips KEY_DISABLED cells. a left
     * move steps left past KEY_SPACER cells, and the cursor otherwise steps
     * right past them */
    KEY_DISABLED = '@',
    KEY_SPACER = '%',
    /* every cell of a two- or three-cell key holds its width's code */
    KEY_TWO_CELLS = '#',
    KEY_THREE_CELLS = '$',
    KEY_DAKUTEN = 0x814a,
    KEY_HANDAKUTEN = 0x814b,
    /* accent keys, which only the US release handles */
    KEY_CIRCUMFLEX = 0x82a0,
    KEY_GRAVE,
    KEY_ACUTE,
    KEY_DIAERESIS,
    KEY_TILDE
};

typedef struct {
    unsigned codes[KEY_COUNT];
} KeyLayout;

/* the key cursor's offset on cell 0, and the cells' pitch, in pixels */
#define KEY_ORIGIN_X 65.0F
#define KEY_ORIGIN_Y 268.0F
#define KEY_PITCH 34.0F

static inline void set_cursor_width(Editor3D *editor, unsigned code)
{
    switch (code) {
    case KEY_TWO_CELLS:
        editor->cursor_width = EDITOR_CURSOR_MEDIUM;
        break;
    case KEY_THREE_CELLS:
        editor->cursor_width = EDITOR_CURSOR_WIDE;
        break;
    default:
        editor->cursor_width = EDITOR_CURSOR_SMALL;
        break;
    }
}

static inline void load_letter(Editor3D *editor, EditorLetter *letter)
{
    editor->model_task = create_font3d(&editor->task, letter);
    editor->ready = 0;
}

/* the letter an accent key edits, the selected one. when selected is count,
 * the place to append, it is the last letter */
static inline EditorLetter *accent_target(Editor3D *editor)
{
    if (editor->selected == editor->count) {
        return editor_letter_at(editor, editor->selected, -1);
    }
    return editor_letter_at(editor, editor->selected, 0);
}

/* common subexpression elimination, loop unrolling and copy propagation are
 * off for editor_keyboard */
#pragma opt_common_subs off
#pragma opt_unroll_loops off
#pragma opt_propagation off

/* the full-width Shift JIS capitals of the Latin keys that take accents. an
 * accented letter is its one-byte Latin-1 code */
#define SJIS_A 0x8260
#define SJIS_E 0x8264
#define SJIS_I 0x8268
#define SJIS_N 0x826d
#define SJIS_O 0x826e
#define SJIS_U 0x8274

#define ACCENT(base, accented)                                                 \
    case base:                                                                 \
        letter->code = accented;                                               \
        changed = 1;                                                           \
        break

void editor_keyboard(Editor3D *editor)
{
#if !defined(JGR_EU) && !defined(JGR_JP)
    KeyLayout kana = *(KeyLayout *)editor_kana_keys;
    KeyLayout latin = *(KeyLayout *)editor_latin_keys;
#endif
    unsigned *keys;
    unsigned code;
    EditorLetter *letter;
    unsigned i;
#if !defined(JGR_EU) && !defined(JGR_JP)
    int changed;
#endif

#if defined(JGR_EU) || defined(JGR_JP)
    if (editor->alphabet == ALPHABET_KANA) {
        keys = editor_kana_keys[0];
    } else {
        keys = editor_language_keys[language];
    }
#else
    if (editor->alphabet == ALPHABET_KANA) {
        keys = kana.codes;
    } else {
        keys = latin.codes;
    }
#endif
    /* without letters, KEY_BLEND's two cells are disabled. the US release
     * disables them in its copy of the grid. the other releases edit the grid
     * itself, so they put the key back */
    if (!editor->count) {
        keys[KEY_BLEND] = KEY_DISABLED;
        keys[KEY_BLEND + 1] = KEY_DISABLED;
#if defined(JGR_EU) || defined(JGR_JP)
    } else {
        keys[KEY_BLEND] = KEY_TWO_CELLS;
        keys[KEY_BLEND + 1] = KEY_TWO_CELLS;
#endif
    }

    if (editor->ready) {
        if ((buttons[0].pressed & PAD_LEFT) ||
            editor_direction_repeats(PAD_LEFT)) {
            do {
                int cursor = editor->cursor;
                if (cursor % KEY_COLUMNS) {
                    set_cursor_width(editor, keys[cursor - 1]);
                    editor->cursor -= editor->cursor_width;
                } else {
                    editor->cursor += KEY_COLUMNS - 1;
                }
            } while (keys[editor->cursor] == KEY_DISABLED);
            while (keys[editor->cursor] == KEY_SPACER) {
                editor->cursor--;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if ((buttons[0].pressed & PAD_RIGHT) ||
                   editor_direction_repeats(PAD_RIGHT)) {
            do {
                int first, cursor, width, row;
                set_cursor_width(editor, keys[editor->cursor]);
                cursor = editor->cursor;
                width = editor->cursor_width;
                row = cursor / KEY_COLUMNS;
                /* row * KEY_COLUMNS, the row's first cell */
                first = (row << 4) - row;
                if (cursor + width <= first + (KEY_COLUMNS - 1)) {
                    editor->cursor += width;
                } else {
                    editor->cursor = first;
                }
            } while (keys[editor->cursor] == KEY_DISABLED);
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }

        if ((buttons[0].pressed & PAD_UP) || editor_direction_repeats(PAD_UP)) {
            do {
                if (-KEY_COLUMNS + editor->cursor >= 0) {
                    editor->cursor -= KEY_COLUMNS;
                } else {
                    editor->cursor =
                        editor->cursor % KEY_COLUMNS + KEY_COUNT - KEY_COLUMNS;
                }
            } while (keys[editor->cursor] == KEY_DISABLED);
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if ((buttons[0].pressed & PAD_DOWN) ||
                   editor_direction_repeats(PAD_DOWN)) {
            do {
                if (editor->cursor + KEY_COLUMNS < KEY_COUNT) {
                    editor->cursor += KEY_COLUMNS;
                } else {
                    editor->cursor %= KEY_COLUMNS;
                }
            } while (keys[editor->cursor] == KEY_DISABLED);
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        while (keys[editor->cursor] == KEY_SPACER) {
            editor->cursor++;
        }
    }

    /* the original scales the cursor to a byte offset in a shift of its own */
#ifdef __MWERKS__
    {
        unsigned cell = editor->cursor;
        cell <<= 2;
        code = *(unsigned *)(cell + (unsigned long)keys);
    }
#else
    code = keys[editor->cursor];
#endif
    /* on a wide key, the cursor moves to the key's first cell */
    set_cursor_width(editor, code);
    switch (editor->cursor_width) {
    case EDITOR_CURSOR_MEDIUM:
        if (editor->cursor >= KEY_BLEND) {
            editor->cursor = KEY_BLEND;
        } else {
            editor->cursor = KEY_BACK;
        }
        break;
    case EDITOR_CURSOR_WIDE:
        if (editor->cursor >= KEY_BRUSH) {
            editor->cursor = KEY_BRUSH;
        } else if (editor->cursor >= KEY_DELETE) {
            editor->cursor = KEY_DELETE;
        } else {
            int group = editor->cursor / 3;
            int first = group << 1;
            first += group;
            editor->cursor = first;
        }
        break;
    }

    if (editor->ready) {
        if (buttons[0].pressed & PAD_A) {
            switch (editor->cursor) {
            case KEY_KANA:
                editor->alphabet = ALPHABET_KANA;
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                break;
            case KEY_LATIN:
                editor->alphabet = ALPHABET_LATIN;
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                break;
            case KEY_PREV:
                if (editor->selected) {
                    editor->selected--;
                    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                }
                break;
            case KEY_NEXT: {
                unsigned selected = editor->selected;
                if (selected < editor->count) {
                    if (selected < EDITOR_LETTERS - 1) {
                        editor->selected++;
                    }
                    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                }
                break;
            }
            case KEY_DELETE:
                if (editor->count && editor->selected < editor->count) {
                    unsigned j;
                    unsigned long offset;
#ifdef __MWERKS__
                    unsigned field;
#endif

                    offset = editor->selected;
                    letter = editor_letter_at(editor, offset, 0);
                    i = 0;
                    do {
                        free_model(letter->shapes[i]);
                        letter->shapes[i] = 0;
                    } while (++i < EDITOR_SHAPES);
                    free_model(letter->model);
                    letter->model = 0;

                    /* shift the letters past selected down a place. i now
                     * holds count's offset, which the original reads count
                     * through. the original's loop steps a byte offset, 72 a
                     * letter */
                    i = MEMBER_OFFSET(Editor3D, count);
                    editor->count--;
                    j = editor->selected;
#ifdef __MWERKS__
                    offset = j << 3;
                    offset += j;
                    offset <<= 3;
                    offset += (unsigned long)editor;
                    for (; j < *(unsigned *)((char *)editor + (field = i));
                         offset += sizeof(EditorLetter), j++) {
                        njMemCopy((void *)(offset +
                                           MEMBER_OFFSET(Editor3D, letters[0])),
                                  (void *)(offset +
                                           MEMBER_OFFSET(Editor3D, letters[1])),
                                  sizeof(EditorLetter));
                    }
#else
                    for (; j < editor->count; ++j) {
                        njMemCopy(&editor->letters[j], &editor->letters[j + 1],
                                  sizeof(EditorLetter));
                    }
#endif
                    editor_center_letters(editor);
                    editor_fit_letters(editor);
                    play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                GARAGE_SOUND_DELETE, -1);
                }
                break;
            case KEY_BACK:
                editor_open_confirm(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
                return;
            case KEY_BRUSH:
                editor->key_index = editor->selected;
                editor_capture(editor);
                editor_set_menu_mode(EDITOR_MENU_BRUSH);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                return;
            case KEY_BLEND:
                if (editor->count) {
                    editor->key_index = editor->selected;
                    editor_open_blend(editor);
                    editor->selected = editor->count;
                    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                    return;
                }
                break;
            default:
                switch (code) {
                case KEY_DISABLED:
                    break;
                /* in Shift JIS each voiced katakana follows its base, as ga
                 * follows ka. the semi-voiced pa to po follow ba to bo. the
                 * cases are the ka, sa, ta and ha rows, ka to ko and so on */
                case KEY_DAKUTEN:
                    if (editor->count) {
                        letter = accent_target(editor);
                        switch (letter->code) {
                        case 0x834a:
                        case 0x834c:
                        case 0x834e:
                        case 0x8350:
                        case 0x8352:
                        case 0x8354:
                        case 0x8356:
                        case 0x8358:
                        case 0x835a:
                        case 0x835c:
                        case 0x835e:
                        case 0x8360:
                        case 0x8363:
                        case 0x8365:
                        case 0x8367:
                        case 0x836e:
                        case 0x8371:
                        case 0x8374:
                        case 0x8377:
                        case 0x837a:
                            letter->code++;
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                            break;
                        }
                    }
                    break;
                case KEY_HANDAKUTEN:
                    if (editor->count) {
                        letter = accent_target(editor);
                        switch (letter->code) {
                        case 0x836e:
                        case 0x8371:
                        case 0x8374:
                        case 0x8377:
                        case 0x837a:
                            letter->code += 2;
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                            break;
                        }
                    }
                    break;
#if !defined(JGR_EU) && !defined(JGR_JP)
                case KEY_CIRCUMFLEX:
                    if (editor->count) {
                        changed = 0;
                        letter = accent_target(editor);
                        switch (letter->code) {
                            ACCENT(SJIS_A, 0xc2);
                            ACCENT(SJIS_E, 0xca);
                            ACCENT(SJIS_I, 0xce);
                            ACCENT(SJIS_O, 0xd4);
                            ACCENT(SJIS_U, 0xdb);
                        }
                        if (changed) {
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                        }
                    }
                    break;
                case KEY_GRAVE:
                    if (editor->count) {
                        changed = 0;
                        letter = accent_target(editor);
                        switch (letter->code) {
                            ACCENT(SJIS_A, 0xc0);
                            ACCENT(SJIS_E, 0xc8);
                            ACCENT(SJIS_U, 0xd9);
                        }
                        if (changed) {
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                        }
                    }
                    break;
                case KEY_ACUTE:
                    if (editor->count) {
                        changed = 0;
                        letter = accent_target(editor);
                        switch (letter->code) {
                            ACCENT(SJIS_A, 0xc1);
                            ACCENT(SJIS_E, 0xc9);
                            ACCENT(SJIS_O, 0xd3);
                            ACCENT(SJIS_U, 0xda);
                        }
                        if (changed) {
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                        }
                    }
                    break;
                case KEY_DIAERESIS:
                    if (editor->count) {
                        changed = 0;
                        letter = accent_target(editor);
                        switch (letter->code) {
                            ACCENT(SJIS_A, 0xc4);
                            ACCENT(SJIS_E, 0xcb);
                            ACCENT(SJIS_I, 0xcf);
                            ACCENT(SJIS_O, 0xd6);
                            ACCENT(SJIS_U, 0xdc);
                        }
                        if (changed) {
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                        }
                    }
                    break;
                case KEY_TILDE:
                    if (editor->count) {
                        changed = 0;
                        letter = accent_target(editor);
                        switch (letter->code) {
                            ACCENT(SJIS_N, 0xd1);
                        }
                        if (changed) {
                            load_letter(editor, letter);
                            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                        GARAGE_SOUND_WRITE, -1);
                        }
                    }
                    break;
#endif
                default:
                    if (editor->count < EDITOR_LETTERS) {
                        EditorLetter *letter;
                        unsigned i;
                        unsigned selected, field;

                        selected = editor->selected;
                        letter = editor_letter_at(editor, selected, 0);
                        /* move the letters from selected up one place, the
                         * last first. their models go with the copies, so
                         * letter lets go of them */
                        if (editor->count) {
                            unsigned count;
                            /* selected now holds its own field's offset,
                             * which the loop reads selected through */
                            selected = MEMBER_OFFSET(Editor3D, selected);
                            for (i = editor->selected;
                                 i < (count = editor->count); i++) {
                                unsigned index =
                                    *(unsigned *)((char *)editor +
                                                  (field = selected)) +
                                    count - i;
                                njMemCopy(editor_letter_at(editor, index, 0),
                                          editor_letter_at(editor, index, -1),
                                          sizeof(EditorLetter));
                            }
                            letter->shapes[0] = 0;
                            letter->shapes[1] = 0;
                            letter->shapes[2] = 0;
                            letter->shapes[3] = 0;
                            letter->shapes[4] = 0;
                            letter->model = 0;
                        }
                        letter->code = code;
                        load_letter(editor, letter);
                        if (editor->selected < EDITOR_LETTERS - 1) {
                            editor->selected++;
                        }
                        editor->count++;
                        play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                    GARAGE_SOUND_WRITE, -1);
                    }
                    break;
                }
                break;
            }
        } else if (buttons[0].pressed & PAD_B) {
            switch (editor->cursor) {
            case KEY_BACK:
                editor_open_confirm(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
                return;
            case KEY_PREV:
            case KEY_NEXT:
                if (editor->selected && editor->selected <= editor->count) {
                    EditorLetter *letter;
                    unsigned i, j;
                    unsigned long offset;
#ifdef __MWERKS__
                    unsigned field;
#endif

                    offset = editor->selected;
                    letter = editor_letter_at(editor, offset, -1);
                    i = 0;
                    do {
                        free_model(letter->shapes[i]);
                        letter->shapes[i] = 0;
                    } while (++i < EDITOR_SHAPES);
                    free_model(letter->model);
                    letter->model = 0;
                    editor->selected--;
                    /* shift the letters past selected down a place. i now
                     * holds count's offset, which the original reads count
                     * through. the original's loop steps a byte offset, 72 a
                     * letter */
                    i = MEMBER_OFFSET(Editor3D, count);
                    editor->count--;
                    j = editor->selected;
#ifdef __MWERKS__
                    offset = j << 3;
                    offset += j;
                    offset <<= 3;
                    offset += (unsigned long)editor;
                    for (; j < *(unsigned *)((char *)editor + (field = i));
                         offset += sizeof(EditorLetter), j++) {
                        njMemCopy((void *)(offset +
                                           MEMBER_OFFSET(Editor3D, letters[0])),
                                  (void *)(offset +
                                           MEMBER_OFFSET(Editor3D, letters[1])),
                                  sizeof(EditorLetter));
                    }
#else
                    for (; j < editor->count; ++j) {
                        njMemCopy(&editor->letters[j], &editor->letters[j + 1],
                                  sizeof(EditorLetter));
                    }
#endif
                    editor_center_letters(editor);
                    editor_fit_letters(editor);
                    play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                                GARAGE_SOUND_DELETE, -1);
                }
                break;
            default:
                editor->cursor_width = EDITOR_CURSOR_MEDIUM;
                editor->cursor = KEY_BACK;
                break;
            }
        }
    }
    editor->cursor_x = editor->cursor % KEY_COLUMNS * KEY_PITCH + KEY_ORIGIN_X;
    editor->cursor_y = editor->cursor / KEY_COLUMNS * KEY_PITCH + KEY_ORIGIN_Y;
}
