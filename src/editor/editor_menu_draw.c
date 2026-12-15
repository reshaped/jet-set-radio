#include "editor/editor_draw_ui.h"
#include "textures/interface.h"
#include "draw/sprites.h"
#include "editor/editor_menu.h"

void editor_draw_modes(EditorMenu *menu)
{
    DRAW_EDITOR_SPRITES(editor_mode_background, 0, 0, -10);
    DRAW_EDITOR_SPRITES(editor_mode_frame, 0, 0, -9);
    DRAW_EDITOR_SPRITES(editor_mode_overlay, 0, 0, -5);
    switch (menu->selection) {
    case EDITOR_BROWSE_FILES:
        DRAW_EDITOR_SPRITES(editor_mode_3d_highlight, 0, 0, -8);
        break;
    case EDITOR_NEW_TAG:
        DRAW_EDITOR_SPRITES(editor_mode_2d_highlight, 0, 0, -8);
        break;
    }
    DRAW_EDITOR_SPRITES(editor_mode_labels, 0, 0, -7);
}
