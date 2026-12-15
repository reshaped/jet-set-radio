#include "timing.h"
#include "editor/editor2d.h"
#include "draw/rectangle.h"
#include "draw/texture_region.h"

void destroy_brush(Task *task)
{
}

#define CANVAS_REGION                                                          \
    0.0F, 0.0F, graffiti_width[editor->size], graffiti_height[editor->size]

void editor_commit_work_layer(Editor2D *editor)
{
    if (editor->mode == BRUSH_ERASE) {
        copy_texture_region(editor->canvas, editor->work_layer, editor->canvas,
                            CANVAS_WORK, CANVAS_REGION);
        upload_texture_region(editor->canvas, editor->work_layer,
                              CANVAS_REGION);
        copy_texture_region(editor->canvas, CANVAS_WORK, editor->canvas,
                            editor->layer, CANVAS_REGION);
        upload_texture_region(editor->canvas, CANVAS_WORK, CANVAS_REGION);
    } else {
        copy_texture_nonzero(editor->canvas, editor->work_layer, editor->canvas,
                             CANVAS_WORK, CANVAS_REGION);
        upload_texture_region(editor->canvas, editor->work_layer,
                              CANVAS_REGION);
        clear_texture_buffer(editor->canvas, CANVAS_WORK);
    }
    editor->work_layer = editor->layer;
}

void editor_convert_work_layer(Editor2D *editor)
{
    if (editor->mode == BRUSH_ERASE) {
        copy_texture_nonzero(editor->canvas, editor->work_layer, editor->canvas,
                             CANVAS_WORK, CANVAS_REGION);
        upload_texture_region(editor->canvas, editor->work_layer,
                              CANVAS_REGION);
        copy_texture_region(editor->canvas, CANVAS_WORK, editor->canvas,
                            editor->work_layer, CANVAS_REGION);
        upload_texture_region(editor->canvas, CANVAS_WORK, CANVAS_REGION);
    } else {
        copy_texture_region(editor->canvas, editor->work_layer, editor->canvas,
                            CANVAS_WORK, CANVAS_REGION);
        upload_texture_region(editor->canvas, editor->work_layer,
                              CANVAS_REGION);
        clear_texture_buffer(editor->canvas, CANVAS_WORK);
    }
    editor->work_layer = editor->layer;
}

/* palette entry index as opaque ARGB. index's base-5 digits, most
 * significant first, are its red, green and blue levels. level n is
 * 16 + 56 * n */
unsigned editor_brush_color(int index)
{
    unsigned r, g, b;
    r = index / COLOR_COLUMNS;
    index -= r * COLOR_COLUMNS;
    g = (unsigned)index / COLOR_LEVELS;
    index -= (g << 2) + (unsigned)g;
    b = index;
    r = (((r << 3) - r) << 3) + 16;
    g = (((g << 3) - g) << 3) + 16;
    b = ((b << 3) - b) << 3;
    return 0xff000000 | (r << 16) | (g << 8) | (b + 16);
}

/* draw the swatch cursor. its top left and bottom right corners stay dark
 * blue. the other two brighten from black to light blue twice a second, as
 * value wraps past 255 */
void editor_draw_flash(Editor2D *editor, float left, float top, float right,
                       float bottom)
{
    Polygon2D polygon;
    SpritePoint points[4];
    unsigned colors[4];
    unsigned char value;

    points[0].x = left;
    points[0].y = top;
    points[1].x = right;
    points[1].y = points[0].y;
    points[2].x = points[1].x;
    points[2].y = bottom;
    points[3].x = points[0].x;
    points[3].y = points[2].y;
    polygon.points = points;
    polygon.colors = colors;
    value = (int)(editor->blink / GAME_TICKS_PER_SECOND * 510.0F);
    polygon.uv = 0;
    colors[0] = FRAME_BLUE;
    colors[1] = 0xff000000 | ((value >> 1) << 16) | ((value >> 1) << 8) | value;
    colors[2] = colors[0];
    colors[3] = colors[1];
    polygon.count = 4;
    njDrawPolygon2D(&polygon, 4, -2.0F, 0);
}
