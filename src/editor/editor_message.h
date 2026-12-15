#ifndef JGR_EDITOR_MESSAGE_H
#define JGR_EDITOR_MESSAGE_H

/* a yes-or-no dialog's choice. yes is the left button */
enum { EDITOR_YES, EDITOR_NO };
/* editor_draw_message's buttons: none, the pair with left or right selected,
 * or one OK button */
enum { MESSAGE_TEXT, MESSAGE_LEFT, MESSAGE_RIGHT, MESSAGE_OK };

/* indexes into editor_labels_3d. each dialog's lines follow its title. the
 * save prompt's lines are 45 to 48, and the confirmation's 50 and 51. the exit
 * dialog's are 53 to 56. each later title is set past the dialog before */
enum EditorTextSlot {
    LABEL_FILE_TITLE,
    LABEL_FILE_DESCRIPTION,
    LABEL_SIZE,
    LABEL_SIZE_HINT,
    LABEL_KEYBOARD,
    LABEL_BRUSH,
    LABEL_KEYBOARD_BACK,
    LABEL_KEYBOARD_BLEND,
    LABEL_BLEND,
    LABEL_BLEND_BACK,
    LABEL_BLEND_TOOLS,
    LABEL_MOVE,
    LABEL_SCALE,
    LABEL_ROTATE,
    LABEL_LENS,
    LABEL_TEXTURE,
    LABEL_TOOLS_BACK,
    LABEL_SAVE,
    LABEL_KEYBOARD_HINT,
    LABEL_BLEND_SELECTION,
    LABEL_BLEND_HINT,
    LABEL_BLEND_LETTER_HINT,
    LABEL_TOOL_HINT,
    LABEL_TOOL_SELECTION,
    LABEL_TRANSFORM_HINT,
    LABEL_LENS_HINT,
    LABEL_TEXTURE_HINT,
    LABEL_PAINT_LAYER_1,
    LABEL_PAINT_LAYER_0,
    LABEL_ERASE,
    LABEL_ERASE_LAYER_1,
    LABEL_ERASE_LAYER_0,
    LABEL_CLEAR_LAYER_1,
    LABEL_CLEAR_LAYER_0,
    LABEL_ZOOM,
    LABEL_SWITCH_FROM_0,
    LABEL_SWITCH_FROM_1,
    LABEL_LETTERS,
    LABEL_BRUSH_HINT,
    LABEL_PAINT_HINT,
    LABEL_ERASE_HINT,
    LABEL_PAINT_LEFT,
    LABEL_PAINT_RIGHT,
    LABEL_ERASE_HELP,
    LABEL_SAVE_TITLE,
    LABEL_SAVE_LINES,
    LABEL_CONFIRM_TITLE = 49,
    LABEL_CONFIRM_LINES,
    LABEL_EXIT_TITLE = 52,
    LABEL_EXIT_LINES,
    LABEL_ERROR_TITLE = 57,
    LABEL_ERROR_LINES
};

enum { MESSAGE_ROWS = 6 };
typedef const char *EditorLabel;
typedef EditorLabel volatile EditorMessage[MESSAGE_ROWS];

/* draw the dialog box with each line centered in its row, a null line left
 * blank. choice is a MESSAGE_* value, and says which buttons to draw */
void editor_draw_message(EditorMessage lines, int choice);

#endif
