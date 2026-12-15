#include "editor/editor_message.h"
#include "timing.h"
#include "editor/editor3d.h"

void editor_select_blend_cursor(Editor3D *editor)
{
    if (editor->count) {
        if (editor->selected < editor->count) {
            editor->cursor = BLEND_FIRST_LETTER + editor->selected;
        } else {
            editor->cursor = BLEND_ALL;
        }
    } else {
        editor->cursor = BLEND_ALL;
    }
    editor->cursor_speed = (4.0F * MOTION_STEP);
}

/* the original keeps this static, so callers in other files link to its
 * address. config/1ST_READ.symbols and its eu and jp copies give that
 * address. the port links them by name */
#ifdef NONMATCHING
void editor_open_tools(Editor3D *editor)
#else
static void editor_open_tools(Editor3D *editor)
#endif
{
    editor->mode = EDITOR_TOOLS;
    editor->selected = EDITOR_NO_SELECTION;
}

int editor_return_to_tools(Editor3D *editor)
{
    int changed = 0;

    switch (editor->mode) {
    case EDITOR_POSITION:
        editor_open_tools(editor);
        editor->cursor = TOOL_MOVE;
        changed = 1;
        break;
    case EDITOR_SCALE:
        editor_open_tools(editor);
        editor->cursor = TOOL_SCALE;
        changed = 1;
        break;
    case EDITOR_ROTATE:
        editor_open_tools(editor);
        editor->cursor = TOOL_ROTATE;
        changed = 1;
        break;
    case EDITOR_LENS:
        editor_open_tools(editor);
        editor->cursor = TOOL_LENS;
        changed = 1;
        break;
    case EDITOR_TEXTURE:
        editor_open_tools(editor);
        editor->cursor = TOOL_TEXTURE;
        changed = 1;
        break;
    }
    return changed;
}

void editor_open_position(Editor3D *editor)
{
    editor->mode = EDITOR_POSITION;
    editor->selected = editor->count;
    editor->cursor = TOOL_WORD;
    editor->saved_position = editor->position;
}

void editor_open_scale(Editor3D *editor)
{
    editor->mode = EDITOR_SCALE;
    editor->selected = editor->count;
    editor->cursor = TOOL_WORD;
    editor->saved_scale = editor->scale;
}

void editor_open_rotation(Editor3D *editor)
{
    editor->mode = EDITOR_ROTATE;
    editor->selected = editor->count;
    editor->cursor = TOOL_WORD;
    editor->saved_rotation.x = editor->rotation.x;
    editor->saved_rotation.y = editor->rotation.y;
    editor->saved_rotation.z = editor->rotation.z;
}

void editor_open_lens(Editor3D *editor)
{
    editor->mode = EDITOR_LENS;
    editor->cursor = TOOL_FIRST_PRESET + editor->lens;
}

void editor_open_texture(Editor3D *editor)
{
    editor->mode = EDITOR_TEXTURE;
    editor->cursor = TOOL_FIRST_PRESET + editor->texture_index;
}

void editor_open_confirm(Editor3D *editor)
{
    editor->previous_mode = editor->mode;
    editor->mode = EDITOR_CONFIRM;
    editor->choice = EDITOR_NO;
}

void editor_open_exit(Editor3D *editor)
{
    editor->previous_mode = editor->mode;
    editor->mode = EDITOR_EXIT;
    editor->choice = EDITOR_NO;
}
