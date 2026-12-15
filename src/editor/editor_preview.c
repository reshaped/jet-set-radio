#include "editor/editor3d.h"

void editor_lens(Editor3D *editor)
{
    editor_lens_controls(editor);
    editor->camera_degrees = editor_camera_degrees[editor->lens];
}

/* common subexpression elimination is off for editor_texture */
#pragma opt_common_subs off
void editor_texture(Editor3D *editor)
{
    EditorTextureLists lists = editor_preview_lists;
    int index;

    editor_texture_controls(editor);
    index = editor->texture_index;
#ifdef NONMATCHING
    if ((unsigned)index >= EDITOR_TEXTURE_COUNT) {
        return;
    }
#endif
    if (editor->textures != lists.items[index]) {
        editor->texture_task = create_font3d_texture(&editor->task, index);
        editor->textures = 0;
    }
}
