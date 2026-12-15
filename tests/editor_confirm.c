#include <assert.h>
#include "editor/editor_draw_ui.h"

EditorScreens editor_confirm_views, editor_confirm_thumbnails;
RenderScreen editor_confirm_screen;
TextureList markedit_00_set_000;
SpriteList *editor_background, *editor_dialog_frame,
    *editor_blend_preview_frame;
const char **editor_labels_3d;
static int dialogs;

void position_sprites(SpriteList *list, float x, float y, float depth)
{
}
void draw_sprites(TextureList *textures, SpriteList *list)
{
}
void njSetScreen(RenderScreen *screen)
{
}
void njUserClipping(int mode, SpritePoint *clip)
{
}
float njRoundOff(float value)
{
    return value;
}
void editor_draw_letters(Editor3D *editor, int flags)
{
}
void editor_draw_scaled_letters(Editor3D *editor, int flags, float scale)
{
}
void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags)
{
}
void set_text_font(int id)
{
}

int plain_full_width(const char *text)
{
    assert(text == editor_labels_3d[LABEL_CONFIRM_TITLE]);
    return 16;
}

void draw_plain_text(int x, int y, float depth, const char *text)
{
    assert(x == 360 && text == editor_labels_3d[LABEL_CONFIRM_TITLE]);
}

void editor_draw_message(EditorMessage lines, int choice)
{
    assert(!lines[0] && !lines[3] && !lines[4] && !lines[5]);
    assert(lines[1] == editor_labels_3d[LABEL_CONFIRM_LINES]);
    assert(lines[2] == editor_labels_3d[LABEL_CONFIRM_LINES + 1]);
    assert(choice == (dialogs ? MESSAGE_RIGHT : MESSAGE_LEFT));
    ++dialogs;
}

int main(void)
{
    const char *english[] = {[LABEL_CONFIRM_TITLE] = "Exit", "Yes", "No"};
    const char *french[] = {[LABEL_CONFIRM_TITLE] = "Quitter", "Oui", "Non"};
    Editor3D editor = {.choice = EDITOR_YES, .previous_mode = EDITOR_KEYS};
    editor_labels_3d = english;
    editor_draw_confirm(&editor);
    editor_labels_3d = french;
    editor.choice = EDITOR_NO;
    editor.previous_mode = EDITOR_BLEND;
    editor_draw_confirm(&editor);
    assert(dialogs == 2);
    return 0;
}
