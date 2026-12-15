#ifndef JGR_EDITOR2D_H
#define JGR_EDITOR2D_H

#include "archives/buffers.h"
#include "draw/texture_buffer.h"
#include "sound/playback.h"
#include "textures/texture.h"

enum {
    BRUSH_TOOLS,
    BRUSH_PAINT,
    BRUSH_ERASE,
    BRUSH_CLEAR,
    BRUSH_ZOOM,
    BRUSH_EXIT
};
enum { STROKE_NONE, STROKE_IDLE, STROKE_PAINT, STROKE_UNDO, STROKE_ERASE };

enum {
    BRUSH_TOOL_PAINT,
    BRUSH_TOOL_ERASE,
    BRUSH_TOOL_CLEAR,
    BRUSH_TOOL_ZOOM,
    BRUSH_TOOL_LAYER,
    BRUSH_TOOL_LETTERS,
    BRUSH_TOOL_SAVE
};

enum {
    BRUSH_CURSOR_HIDDEN = 1,
    BRUSH_CURSOR_MEDIUM,
    BRUSH_CURSOR_WIDE,
    BRUSH_CURSOR_SWATCH,
    BRUSH_CURSOR_PREVIEW
};

/* the brush's zoom choices */
#define ZOOM_LEVELS 3
/* the palette entries from one gray to the next, COLOR_COLUMNS +
 * COLOR_LEVELS + 1. each step is a level in each channel */
#define GRAY_STEP 31

/* the palette, and Editor2D.cursor's values past BRUSH_TOOL_SAVE. swatch n
 * shows palette entry n, in COLOR_LEVELS rows of COLOR_COLUMNS. gray n shows
 * entry COLOR_COUNT - 1 - n * GRAY_STEP, down the diagonal from the
 * lightest */
enum {
    COLOR_LEVELS = 5,
    COLOR_COLUMNS = COLOR_LEVELS * COLOR_LEVELS,
    COLOR_COUNT = COLOR_COLUMNS * COLOR_LEVELS,
    BRUSH_COLOR_FIRST = BRUSH_TOOL_SAVE + 1,
    FIRST_GRAY = BRUSH_COLOR_FIRST + COLOR_COUNT,
    FIRST_ZOOM = FIRST_GRAY + COLOR_LEVELS,
    CLEAR_YES = FIRST_ZOOM + ZOOM_LEVELS,
    CLEAR_NO
};
/* the palette's bottom row, COLOR_LEVELS - 1, and its lightest entry,
 * COLOR_COUNT - 1 */
#define BOTTOM_ROW 4
#define LIGHTEST_COLOR 124

/* the palette on screen, in pixels. SWATCH_X and SWATCH_Y place swatch 0, and
 * GRAY_X the grays' column */
#define SWATCH_X 64.0F
#define SWATCH_Y 376.0F
#define SWATCH_PITCH 13.0F
#define SWATCH_SIZE 12.0F
#define GRAY_X 389.0F
/* the zoom choices' boxes, ZOOM_PITCH apart from the first at (ZOOM_X,
 * ZOOM_Y) */
#define ZOOM_X 228.0F
#define ZOOM_Y 388.0F
#define ZOOM_PITCH 60.0F
#define ZOOM_WIDTH 56.0F
#define ZOOM_HEIGHT 32.0F

/* where the brush panel's medium cursor sprite lies on each button, in
 * pixels. the paint, erase, clear and zoom tools lie 67 apart */
#define PAINT_TOOL_X (-432.0F)
#define ERASE_TOOL_X (-365.0F)
#define CLEAR_TOOL_X (-298.0F)
#define ZOOM_TOOL_X (-231.0F)
#define SAVE_TOOL_X 67.0F
/* the clear prompt's yes and no buttons */
#define CLEAR_YES_X (-239.0F)
#define CLEAR_NO_X (-127.0F)
#define CLEAR_CHOICE_Y 78.0F
/* the brush panel's dark blue, which frames the swatch cursor, the color
 * swatch and the zoom cursor */
#define FRAME_BLUE 0xff00006e

/* the brush's window on the canvas, at most BRUSH_VIEW_WIDTH by
 * BRUSH_VIEW_HEIGHT pixels, drawn about (BRUSH_VIEW_X, BRUSH_VIEW_Y). it
 * centers on the brush where the canvas's edges allow */
#define BRUSH_VIEW_X 320
#define BRUSH_VIEW_Y 192
#define BRUSH_VIEW_WIDTH 512.0F
#define BRUSH_VIEW_HEIGHT 256.0F
/* the brush's speed at full stick and zoom 1, in pixels a second */
#define BRUSH_SPEED 180.0F

/* the canvas's layers. layers 0 to PAINT_LAYERS - 1 hold paint, and
 * CANVAS_LETTERS the captured lettering. CANVAS_WORK holds the brush's pending
 * stroke, which Y undoes. a save renders the paint and the lettering into
 * CANVAS_WORK to encode them */
enum { CANVAS_WORK = 2, CANVAS_LETTERS, CANVAS_COUNT };
#define PAINT_LAYERS 2

typedef struct {
    TextureBuffer slots[CANVAS_COUNT];
} CanvasSet;

/* the trigger's pressures, which pick a row of masks */
#define BRUSH_PRESSURES 4
/* the fills a paint sample makes, each up to a pixel inside the last on every
 * side */
#define BRUSH_PASSES 3

/* pattern[pressure][pass] is a PATTERN_BIT mask. the sample's BrushPoint.mask
 * is the pressure */
typedef struct {
    unsigned pattern[BRUSH_PRESSURES][BRUSH_PASSES];
} BrushMasks;

/* a template for the canvas's layers. editor_start_canvas sizes a copy for
 * the chosen tag and creates the canvas from it */
extern CanvasSet editor_canvases;
extern BrushMasks editor_brush_masks;

/* the samples a stroke joins, this tick's and the last */
#define STROKE_POINTS 2

/* a brush sample: its center in canvas pixels and the half side of its
 * square */
typedef struct {
    float x, y, radius;
    unsigned color;
    unsigned mask; /* the trigger's pressure in quarters, 0 to 3 */
} BrushPoint;

typedef struct {
    Task task;
    int mode, previous_mode;
    TextureList *canvas;
    int size;
    /* layer is the paint layer chosen, and work_layer the one CANVAS_WORK's
     * stroke belongs to. each commit sets work_layer to layer */
    int layer, work_layer;
    float x, y, speed;
    int stroke;
    /* this tick's sample and the last, which a stroke joins. LAST_POINT in
     * editor_draw_brush.c reads previous as point + 1 */
    BrushPoint point, previous;
    unsigned point_count; /* the stroke's samples so far, to STROKE_POINTS */
    unsigned color;
    int zoom, cursor;
    int cursor_sprite;
    float cursor_x, cursor_y;
    int choice, palette_cursor;
    float blink; /* ticks into the swatch cursor's one-second cycle */
    int enabled;
    SoundEffect *sound;
} Editor2D;

/* editor_zoom[Editor2D.zoom] magnifies the brush's view of the canvas */
extern float editor_zoom[ZOOM_LEVELS];
/* a tag's width and height in pixels, by size */
extern int graffiti_width[3], graffiti_height[3];

/* the canvas's place on screen at zoom 1, by tag size. Editor2D.x and y
 * range over it */
extern int preview_width[3], preview_height[3];
extern float preview_x[3], preview_y[3];

/* put the brush task, if there is one, on its toolbar with the cursor on
 * paint */
void reset_brush_mode(void);
/* commit CANVAS_WORK's stroke to work_layer, then start CANVAS_WORK over
 * for layer and make that work_layer. while erasing, the commit
 * copies every pixel, and CANVAS_WORK starts as a copy of the layer.
 * otherwise the commit copies the nonzero pixels, and CANVAS_WORK starts
 * empty */
void editor_commit_work_layer(Editor2D *editor);
/* do the same once the caller has changed the mode into or out of erase.
 * the commit follows the mode left, and the start the mode entered */
void editor_convert_work_layer(Editor2D *editor);
void editor_draw_flash(Editor2D *editor, float left, float top, float right,
                       float bottom);
/* move the brush by the stick, then take this tick's sample and stroke from
 * the triggers and Y */
void editor_move_brush(Editor2D *editor);
void editor_brush_controls(Editor2D *editor);
void editor_brush_exit(Editor2D *editor);
void editor_draw_brush(Editor2D *editor);
void editor_draw_brush_panel(Editor2D *editor);
void editor_draw_brush_exit(Editor2D *editor);
unsigned editor_brush_color(int index);

/* update_brush takes input, and draw_brush draws, only while the editor menu
 * enables the brush */
void update_brush(Task *task);
void draw_brush(Task *task);
void init_brush(Task *task);
void destroy_brush(Task *task);

#endif
