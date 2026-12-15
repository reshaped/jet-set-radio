#ifndef JGR_EDITOR3D_H
#define JGR_EDITOR3D_H

#include "motion/model_pool.h"
#include "editor/editor_views.h"
#include "hud/font3d.h"
#include "task/task.h"

enum {
    EDITOR_KEYS,
    EDITOR_BLEND,
    EDITOR_TOOLS,
    EDITOR_POSITION,
    EDITOR_SCALE,
    EDITOR_ROTATE,
    EDITOR_LENS,
    EDITOR_TEXTURE,
    EDITOR_CONFIRM,
    EDITOR_EXIT
};

enum { EDITOR_LETTERS = 7 };
/* the letters' pitch along x in a new tag. the marker past the last letter
 * sits this far beyond it */
#define LETTER_SPACING 2.4F
/* Editor3D.selected's values past any count. EDITOR_ROTATE_LETTERS turns
 * every letter alike, and EDITOR_NO_SELECTION selects nothing */
enum {
    EDITOR_ROTATE_LETTERS = EDITOR_LETTERS + 1,
    EDITOR_NO_SELECTION = EDITOR_LETTERS + 2
};

/* Editor3D.cursor_width, which picks the cursor sprite. on the keyboard it is
 * also the number of cells the key spans, which the cursor steps by */
enum EditorCursorWidth {
    EDITOR_CURSOR_HIDDEN,
    EDITOR_CURSOR_SMALL,
    EDITOR_CURSOR_MEDIUM,
    EDITOR_CURSOR_WIDE
};

/* Editor3D.cursor on the blend panel. past its toolbar, BLEND_ALL selects
 * the whole tag and BLEND_FIRST_LETTER + n letter n */
enum BlendCursor {
    BLEND_ADJUST,
    BLEND_BRUSH,
    BLEND_BACK,
    BLEND_TOOLS,
    BLEND_ALL,
    BLEND_FIRST_LETTER,
    BLEND_RESET = BLEND_FIRST_LETTER + EDITOR_LETTERS
};
/* the wide cursor sprite's offset on BLEND_ADJUST, in pixels from its place on
 * BLEND_BRUSH */
#define BLEND_ADJUST_X (-330)

/* the blend picker's range on screen: BLEND_PICKER_RADIUS pixels about
 * (BLEND_PICKER_X, BLEND_PICKER_Y). a blend point is the picker's offset from
 * there, in radii */
#define BLEND_PICKER_X 516.0F
#define BLEND_PICKER_Y 190.0F
#define BLEND_PICKER_RADIUS 80.0F
/* the blend point's change per pixel, 1 / BLEND_PICKER_RADIUS */
#define BLEND_PICKER_SCALE 0.0125F

/* Editor3D.cursor on the tool panels. past their toolbar, TOOL_WORD,
 * TOOL_ALL_ROTATIONS and TOOL_FIRST_LETTER + n choose what a transform moves.
 * the lens and texture panels number their choices from TOOL_FIRST_PRESET */
enum ToolCursor {
    TOOL_MOVE,
    TOOL_SCALE,
    TOOL_ROTATE,
    TOOL_LENS,
    TOOL_TEXTURE,
    TOOL_BRUSH,
    TOOL_BACK,
    TOOL_SAVE,
    TOOL_WORD,
    TOOL_ALL_ROTATIONS,
    TOOL_FIRST_LETTER,
    TOOL_RESET = TOOL_FIRST_LETTER + EDITOR_LETTERS,
    TOOL_FIRST_PRESET,
    TOOL_LAST_LENS = 21,
    TOOL_LENS_END
};

/* where set_tool_cursor puts a cursor sprite, in pixels from its place on the
 * first button of its kind. the small sprite starts on TOOL_MOVE, and the
 * other transform tools lie TOOL_SCALE_X to TOOL_TEXTURE_X right of it */
#define TOOL_SCALE_X 40
#define TOOL_ROTATE_X 80
#define TOOL_LENS_X 120
#define TOOL_TEXTURE_X 160
/* the medium sprite starts on TOOL_BACK or BLEND_BACK. TOOL_SAVE and
 * BLEND_TOOLS lie BUTTON_PITCH right of it, and the reset button RESET_Y below
 * them */
#define BUTTON_PITCH 67
#define RESET_Y 83

/* the glyph strip under the tag on the tool and blend panels, in pixels.
 * letter i's glyph lies LETTER_PITCH * i right of letter 0's. a glyph drawn
 * half again as large lies at GLYPH_LARGE_Y, 12 pixels above a plain one */
#define LETTER_PITCH 48
#define GLYPH_LARGE_Y 388
#define GLYPH_Y 400
/* letter 0's x on the blend panel, and on the EU and JP releases' tool
 * panels. a one-byte glyph lies at SINGLE_X, or SINGLE_LARGE_X drawn large,
 * and a two-byte glyph at DOUBLE_X or DOUBLE_LARGE_X */
#define SINGLE_LARGE_X 158
#define SINGLE_X 170
#define DOUBLE_LARGE_X 148
#define DOUBLE_X 160

typedef struct {
    Task task;
    int mode, previous_mode;
    int alphabet;
    TextureList *target;
    int size;
    /* the letters below count are the tag's, and own their models. a deletion
     * that shifts letters down leaves letters[count] a copy of the last. its
     * models are letters[count - 1]'s */
    EditorLetter letters[EDITOR_LETTERS];
    /* selected is a letter below count, or count for the whole tag. on the
     * keyboard, count is the place to append. key_index and blend_index keep
     * selected while the keyboard and the blend panel are closed */
    unsigned count, selected, key_index, blend_index;
    TextureList *textures;
    int texture_index, lens;
    float blend_x, blend_y;
    Vec3 position;
    Angles rotation;
    Vec3 scale; /* log2 of the scale factor, times GAME_TICKS_PER_SECOND */
    Vec3 reserved;
    float camera_degrees;
    Vec3 saved_position;
    Angles saved_rotation;
    Vec3 saved_scale;
    int reset_requested, restore_requested, preserve_layout;
    /* the blend picker's point on screen. nothing reads cursor_speed */
    float picker_x, picker_y, cursor_speed;
    /* cursor is the panel's choice. cursor_width picks the sprite drawn on it,
     * and set_tool_cursor places that sprite */
    int cursor, cursor_width;
    float cursor_x, cursor_y;
    int choice;
    Task *texture_task, *model_task;
    int ready, enabled;
} Editor3D;

static inline void set_tool_cursor(Editor3D *editor, float x, float y,
                                   int width)
{
    editor->cursor_x = x;
    editor->cursor_y = y;
    editor->cursor_width = width;
}

static inline EditorLetter *editor_letter_at(Editor3D *editor, unsigned index,
                                             int delta)
{
#ifdef __MWERKS__
    /* the original takes &editor->letters[index + delta] with
     * index * sizeof(EditorLetter), 72, in shifts and adds */
    unsigned offset = index << 3;
    offset += index;
    offset <<= 3;
    offset += (unsigned)editor;
    return (EditorLetter *)(offset + ((unsigned)&((Editor3D *)0)->letters +
                                      delta * sizeof(EditorLetter)));
#else
    return &editor->letters[index + delta];
#endif
}

/* offset gets the byte offset in an EditorScreens of the view for tag size
 * size. the original multiplies by sizeof(RenderScreen), 20, in shifts and
 * adds. the port maps a size past 2 to view 0 */
#ifdef __MWERKS__
#define EDITOR_VIEW_OFFSET(offset, size)                                       \
    do {                                                                       \
        unsigned view_index = (size);                                          \
        (offset) = view_index << 2;                                            \
        (offset) += view_index;                                                \
        (offset) <<= 2;                                                        \
    } while (0)
#else
#define EDITOR_VIEW_OFFSET(offset, size) ((offset) = editor_view_offset(size))
static inline unsigned editor_view_offset(unsigned size)
{
    return size < 3 ? size * sizeof(RenderScreen) : 0;
}
#endif

/* load font texture set index, or point the load in progress at it, and
 * return the loading task. the set is loaded once no TASK_FONT3D_TEXTURE
 * task remains */
Task *create_font3d_texture(Task *parent, int index);
/* move the lettering task's cursor home, if the task exists. on the keyboard
 * home is the current alphabet's key, and on the blend panel BLEND_ADJUST. the
 * other panels keep their cursor */
void editor_reset_key_cursor(void);
void editor_open_keyboard(Editor3D *editor);
void editor_open_blend(Editor3D *editor);
void editor_select_blend_cursor(Editor3D *editor);
int editor_return_to_tools(Editor3D *editor);
void editor_open_position(Editor3D *editor);
void editor_open_scale(Editor3D *editor);
void editor_open_rotation(Editor3D *editor);
void editor_open_lens(Editor3D *editor);
void editor_open_texture(Editor3D *editor);
/* ask before going back a step. the keyboard goes back to the size choice, and
 * the blend panel to the keyboard. editor_confirm returns to no other mode, so
 * open it only from those two */
void editor_open_confirm(Editor3D *editor);
void editor_open_exit(Editor3D *editor);
void editor_keyboard(Editor3D *editor);
void editor_weights(float x, float y, float *left, float *up, float *right,
                    float *down, float *center);
void editor_blend(Editor3D *editor);
void editor_tools(Editor3D *editor);
void editor_position(Editor3D *editor);
void editor_scale(Editor3D *editor);
void editor_rotate(Editor3D *editor);
void editor_lens(Editor3D *editor);
void editor_texture(Editor3D *editor);
void editor_lens_controls(Editor3D *editor);
void editor_texture_controls(Editor3D *editor);
void editor_confirm(Editor3D *editor);
void editor_exit(Editor3D *editor);
/* reset the lens and the rotations, center the letters and fit the tag. it
 * ends in editor_fit_letters, and leaves Ninja's matrices as that does */
void editor_reset_transform(Editor3D *editor);
/* render the tag into CANVAS_LETTERS through the capture view for its size */
void editor_capture(Editor3D *editor);
void editor_center_letters(Editor3D *editor);
/* scale the tag to span four fifths of its canvas, by whichever of width and
 * height binds. the letters' scales go to zero. the tag's measure is its
 * letters' mesh radii side by side. a tag with letters leaves the camera's
 * matrix current, one level deeper on Ninja's stack than it found. an empty
 * tag takes scale 0 and leaves the stack alone */
void editor_fit_letters(Editor3D *editor);

void editor_draw_keyboard(Editor3D *editor);
void editor_draw_blend(Editor3D *editor);
void editor_draw_tools(Editor3D *editor);
void editor_draw_confirm(Editor3D *editor);
void editor_draw_exit(Editor3D *editor);

/* update_editor takes finished texture and model loads even while the menu
 * has the lettering task disabled */
void update_editor(Task *task);
void draw_editor(Task *task);
void init_editor(Task *task);
void destroy_editor(Task *task);

#endif
