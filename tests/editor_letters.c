#include <assert.h>
#include <string.h>
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "input/input.h"
#include "sound/playback.h"

Buttons buttons[INPUT_PAD_COUNT];
Stick sticks[INPUT_PAD_COUNT];
Triggers triggers[INPUT_PAD_COUNT];
unsigned editor_kana_keys[KEY_ROWS][KEY_COLUMNS];
unsigned editor_latin_keys[KEY_ROWS][KEY_COLUMNS];

static Model shapes[3][EDITOR_SHAPES], models[3];
static unsigned freed;

float njSin(int angle)
{
    assert(angle == 0);
    return 0;
}

float njCos(int angle)
{
    assert(angle == 0);
    return 1;
}

void editor_tools(Editor3D *editor)
{
    assert(editor->selected == 1);
}

void editor_reset_rotation(Editor3D *editor)
{
    assert(0);
}

int editor_direction_repeats(unsigned direction)
{
    return 0;
}

void editor_capture(Editor3D *editor)
{
    assert(0);
}

void editor_set_menu_mode(int mode)
{
    assert(0);
}

void editor_open_confirm(Editor3D *editor)
{
    assert(0);
}

void editor_open_blend(Editor3D *editor)
{
    assert(0);
}

Task *create_font3d(Task *parent, FontLetter *letter)
{
    assert(0);
    return 0;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == EFFECT_DIRECT_SHOT && bank == BANK_GARAGE &&
           sound == GARAGE_SOUND_DELETE);
    return 0;
}

void free_model(Model *model)
{
    if (freed < EDITOR_SHAPES) {
        assert(model == &shapes[1][freed]);
    } else {
        assert(model == &models[1]);
    }
    freed++;
}

void njMemCopy(void *dest, const void *src, int size)
{
    assert(size == sizeof(EditorLetter));
    memcpy(dest, src, size);
}

void editor_center_letters(Editor3D *editor)
{
    assert(editor->count == 2);
}

void editor_fit_letters(Editor3D *editor)
{
    assert(editor->selected == 1);
}

static void rotate_middle(void)
{
    Editor3D editor = {0};
    editor.count = 3;
    editor.selected = 1;
    sticks[0].length = 1;
    editor_rotate(&editor);
    assert(editor.rotation.x == 0);
    assert(editor.letters[0].rotation.x == 0);
    assert(editor.letters[1].rotation.x == -182);
    assert(editor.letters[2].rotation.x == 0);
}

static void delete_middle(int cursor, int selected, unsigned button)
{
    Editor3D editor = {0};
    unsigned i, j;
    editor.ready = 1;
    editor.count = 3;
    editor.selected = selected;
    editor.cursor = cursor;
    for (i = 0; i < editor.count; i++) {
        editor.letters[i].code = 'A' + i;
        editor.letters[i].model = &models[i];
        for (j = 0; j < EDITOR_SHAPES; j++) {
            editor.letters[i].shapes[j] = &shapes[i][j];
        }
    }
    freed = 0;
    buttons[0].pressed = button;
    editor_keyboard(&editor);
    assert(freed == EDITOR_SHAPES + 1);
    assert(editor.count == 2 && editor.selected == 1);
    assert(editor.letters[0].code == 'A');
    assert(editor.letters[1].code == 'C');
    assert(editor.letters[1].model == &models[2]);
    for (j = 0; j < EDITOR_SHAPES; j++) {
        assert(editor.letters[1].shapes[j] == &shapes[2][j]);
    }
}

int main(void)
{
    rotate_middle();
    /* A on KEY_DELETE removes the selected letter */
    delete_middle(KEY_DELETE, 1, PAD_A);
    /* B on KEY_PREV removes the letter before the selected one */
    delete_middle(KEY_PREV, 2, PAD_B);
    return 0;
}
