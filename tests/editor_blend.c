#include <assert.h>
#include <string.h>
#include "input/input.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"

Buttons buttons[INPUT_PAD_COUNT];
Stick sticks[INPUT_PAD_COUNT];

static Editor3D editor;
static Model shapes[EDITOR_LETTERS][EDITOR_SHAPES], original[EDITOR_LETTERS];
static Model blended[EDITOR_LETTERS];
static unsigned built, held;
static int phase, centered, fitted, last_sound, captured, menu_mode, confirmed,
    tools;

static void prepare(void)
{
    unsigned i, j;

    memset(&editor, 0, sizeof(editor));
    editor.count = 4;
    editor.picker_x = 516;
    editor.picker_y = 190;
    for (i = 0; i < editor.count; ++i) {
        EditorLetter *letter = &editor.letters[i];
        letter->blend_x = (i & 2) ? 0.5F : -0.5F;
        letter->blend_y = (i & 1) ? 0.25F : -0.25F;
        letter->model = &original[i];
        for (j = 0; j < EDITOR_SHAPES; ++j) {
            letter->shapes[j] = &shapes[i][j];
        }
    }
    held = buttons[0].pressed = 0;
    sticks[0] = (Stick){0};
    centered = fitted = captured = menu_mode = confirmed = tools = 0;
    last_sound = -1;
    built = phase = 0;
}

int editor_direction_repeats(unsigned direction)
{
    return held == direction;
}
float njSin(int angle)
{
    assert(angle == sticks[0].angle);
    return angle == 0x4000;
}
float njCos(int angle)
{
    assert(angle == sticks[0].angle);
    return angle == 0;
}

/* each test cursor lies on an axis through the picker's center, a whole
 * number of units away. this stub finds only such roots */
float njSqrt(float square)
{
    int i;
    for (i = 0; i <= 84; ++i) {
        if (i * i == square) {
            return (float)i;
        }
    }
    assert(0);
    return 0;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == EFFECT_DIRECT_MIDI && !parent && !position &&
           bank == BANK_SYSTEM && channel == -1);
    last_sound = sound;
    return 0;
}

void editor_select_blend_cursor(Editor3D *e)
{
    assert(e == &editor);
    e->cursor = BLEND_ALL;
}
void editor_capture(Editor3D *e)
{
    assert(e == &editor);
    ++captured;
}
void editor_set_menu_mode(int mode)
{
    assert(captured == 1);
    menu_mode = mode;
}
void editor_open_confirm(Editor3D *e)
{
    assert(e == &editor);
    ++confirmed;
}
void editor_open_tools(Editor3D *e)
{
    assert(e == &editor);
    ++tools;
}

void free_model(Model *model)
{
    assert(!phase && built < editor.count && model == &original[built]);
    phase = 1;
}

/* the weights differ, so blend_models can check which two a letter's
 * quadrant picks */
void editor_weights(float x, float y, float *left, float *up, float *right,
                    float *down, float *center)
{
    assert(phase == 1 && x == editor.letters[built].blend_x &&
           y == editor.letters[built].blend_y);
    *left = 0.125F;
    *up = 0.25F;
    *right = 0.375F;
    *down = 0.5F;
    *center = 0.625F;
    phase = 2;
}

Model *blend_models(Model *x, Model *y, Model *center, float wx, float wy,
                    float wc)
{
    int left = editor.letters[built].blend_x < 0;
    int up = editor.letters[built].blend_y < 0;

    assert(phase == 2);
    assert(x == &shapes[built][left ? 0 : 2] &&
           y == &shapes[built][up ? 1 : 3]);
    assert(center == &shapes[built][4] && wc == 0.625F);
    assert(wx == (left ? 0.125F : 0.375F) && wy == (up ? 0.25F : 0.5F));
    phase = 0;
    return &blended[built++];
}

void editor_center_letters(Editor3D *e)
{
    assert(e == &editor && !phase && built == editor.count);
    ++centered;
}
void editor_fit_letters(Editor3D *e)
{
    assert(e == &editor && centered == 1);
    ++fitted;
}

static void rebuild(void)
{
    unsigned i;
    editor_blend(&editor);
    assert(!phase && built == editor.count);
    assert(centered == !editor.preserve_layout && fitted == centered);
    for (i = 0; i < built; ++i) {
        assert(editor.letters[i].model == &blended[i]);
    }
}

int main(void)
{
    unsigned i;

    prepare();
    editor.cursor = BLEND_FIRST_LETTER;
    buttons[0].pressed = PAD_RIGHT;
    rebuild();
    assert(editor.cursor == BLEND_FIRST_LETTER + 1 && editor.selected == 1 &&
           last_sound == MENU_SOUND_CURSOR);
    assert(editor.picker_x == 476 && editor.picker_y == 210 &&
           editor.cursor_width == EDITOR_CURSOR_HIDDEN);
    assert(editor.letters[0].blend_y == -0.25F &&
           editor.letters[3].blend_x == 0.5F);

    prepare();
    editor.cursor = BLEND_FIRST_LETTER;
    editor.picker_y = 180;
    sticks[0].length = 1;
    editor.preserve_layout = 1;
    rebuild();
    assert(editor.picker_y == 176 &&
           editor.letters[0].blend_y == -14 * 0.0125F);
    assert(editor.letters[1].blend_y == 0.25F);

    prepare();
    editor.cursor = BLEND_ALL;
    editor.selected = editor.count;
    editor.picker_x = 595;
    sticks[0].angle = 0x4000;
    sticks[0].length = 1;
    rebuild();
    assert(editor.picker_x == 596 && editor.picker_y == 190);
    assert(editor.blend_x == 1 && !editor.blend_y);
    for (i = 0; i < built; ++i) {
        assert(editor.letters[i].blend_x == 1 && !editor.letters[i].blend_y);
    }

    prepare();
    editor.cursor = BLEND_RESET;
    editor.blend_y = 0.75F;
    buttons[0].pressed = PAD_A;
    rebuild();
    assert(editor.reset_requested && editor.selected == editor.count &&
           last_sound == MENU_SOUND_CONFIRM);
    assert(editor.cursor_x == 67 && editor.cursor_y == 83 &&
           editor.cursor_width == EDITOR_CURSOR_MEDIUM);
    for (i = 0; i < built; ++i) {
        assert(!editor.letters[i].blend_x && !editor.letters[i].blend_y);
    }

    prepare();
    editor.cursor = BLEND_FIRST_LETTER + 3;
    buttons[0].pressed = PAD_RIGHT;
    editor_blend(&editor);
    assert(editor.cursor == BLEND_RESET &&
           editor.selected == EDITOR_NO_SELECTION && !built && !centered);
    buttons[0].pressed = 0;
    held = PAD_LEFT;
    rebuild();
    assert(editor.cursor == BLEND_FIRST_LETTER + 3 && editor.selected == 3 &&
           last_sound == MENU_SOUND_CURSOR);

    prepare();
    buttons[0].pressed = PAD_A;
    editor.blend_x = -0.5F;
    rebuild();
    assert(editor.cursor == BLEND_ALL && editor.selected == editor.count &&
           editor.picker_x == 476);
    assert(last_sound == MENU_SOUND_CONFIRM &&
           editor.letters[2].blend_x == -0.5F);

    prepare();
    editor.cursor = BLEND_BRUSH;
    buttons[0].pressed = PAD_A;
    editor_blend(&editor);
    assert(menu_mode == EDITOR_MENU_BRUSH && captured == 1 &&
           last_sound == MENU_SOUND_CONFIRM && !built);

    prepare();
    editor.cursor = BLEND_BACK;
    buttons[0].pressed = PAD_B;
    editor_blend(&editor);
    assert(confirmed == 1 && last_sound == MENU_SOUND_CANCEL && !built);

    prepare();
    editor.cursor = BLEND_TOOLS;
    editor.selected = 2;
    buttons[0].pressed = PAD_A;
    editor_blend(&editor);
    assert(tools == 1 && editor.blend_index == 2 &&
           editor.cursor == TOOL_MOVE && editor.preserve_layout);
    assert(last_sound == MENU_SOUND_CONFIRM && !built);
    return 0;
}
