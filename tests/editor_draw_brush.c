#include <assert.h>
#include <string.h>
#include "editor/editor2d.h"
#include "editor/editor_draw_ui.h"
#include "draw/texture_paint.h"

/* the screen point editor_draw_brush centers the canvas view on. every
 * size's preview in mark_editor.c centers there too */
#define CENTER_X 320
#define CENTER_Y 192

/* mark_editor.c, linked for its preview tables, also names slots in these
 * three archive buffers */
unsigned char enemy_buffer[0x100000], markedit_buffer[0x200],
    game_buffer[0x100];
TextureList markedit_00_set_000;
static SpriteList brush, eraser;
SpriteList *editor_paint_cursor = &brush, *editor_erase_cursor = &eraser;

static Editor2D editor;
static TextureList canvas;
static struct {
    int filtering, screens, borders, draws, sprites, controls;
    unsigned layers[4];
    float depth[4];
    int fills, fans, copies, clears, uploads, regions;
    unsigned from, to, upload[2], color[4], pattern[4];
    SpritePoint points[4][6];
    TextureFrame frame;
    SpriteList *cursor;
    float cx, cy;
} logbook;

static void reset(int mode, int stroke, int points, int zoom)
{
    memset(&logbook, 0, sizeof(logbook));
    memset(&editor, 0, sizeof(editor));
    editor.mode = mode;
    editor.stroke = stroke;
    editor.canvas = &canvas;
    editor.point_count = points;
    editor.zoom = zoom;
    editor.size = 2;
    editor.layer = 1;
    editor.x = CENTER_X;
    editor.y = CENTER_Y;
    editor.point = (BrushPoint){40, 45, 4, 0xff12ab34, 0};
    editor.previous = (BrushPoint){20, 25, 3, 0, 3};
}

void njTextureFilterMode(int mode)
{
    assert(mode == logbook.filtering);
    ++logbook.filtering;
}

void njSetScreen(RenderScreen *screen)
{
    assert(logbook.filtering == 1);
    assert(screen->w == 640 && screen->h == 480);
    ++logbook.screens;
}

void njControl3D(unsigned flags)
{
    assert(!flags);
    ++logbook.controls;
}

void clear_texture_buffer(TextureList *list, unsigned index)
{
    assert(list == &canvas && index == CANVAS_WORK);
    ++logbook.clears;
}

void upload_texture_buffer(TextureList *list, unsigned index)
{
    assert(list == &canvas && logbook.uploads < 2);
    logbook.upload[logbook.uploads++] = index;
}

void upload_texture_region(TextureList *list, unsigned index, float x0,
                           float y0, float x1, float y1)
{
    assert(list == &canvas && index == CANVAS_WORK);
    assert(x0 == 0 && y0 == 0 && x1 == 512 && y1 == 128);
    ++logbook.regions;
}

static void copy_layer(TextureList *dst, unsigned to, TextureList *src,
                       unsigned from, float x0, float y0, float x1, float y1)
{
    assert(dst == &canvas && src == &canvas);
    assert(x0 == 0 && y0 == 0 && x1 == 512 && y1 == 128);
    logbook.to = to;
    logbook.from = from;
    ++logbook.copies;
}

void copy_texture_region(TextureList *dst, unsigned to, TextureList *src,
                         unsigned from, float x0, float y0, float x1, float y1)
{
    assert(editor.mode == BRUSH_ERASE);
    copy_layer(dst, to, src, from, x0, y0, x1, y1);
}

void copy_texture_nonzero(TextureList *dst, unsigned to, TextureList *src,
                          unsigned from, float x0, float y0, float x1, float y1)
{
    assert(editor.mode == BRUSH_PAINT);
    copy_layer(dst, to, src, from, x0, y0, x1, y1);
}

void fill_texture_rectangle(TextureList *list, unsigned index, float x0,
                            float y0, float x1, float y1, unsigned color,
                            unsigned pattern)
{
    int i = logbook.fills++;
    assert(list == &canvas && index == CANVAS_WORK && i < 4);
    logbook.color[i] = color;
    logbook.pattern[i] = pattern;
    logbook.points[i][0] = (SpritePoint){x0, y0};
    logbook.points[i][1] = (SpritePoint){x1, y1};
}

void fill_texture_fan(TextureList *list, unsigned index, SpritePoint *points,
                      unsigned count, unsigned color, unsigned pattern)
{
    int i = logbook.fills++;
    assert(list == &canvas && index == CANVAS_WORK && i < 3 && count == 6);
    ++logbook.fans;
    logbook.color[i] = color;
    logbook.pattern[i] = pattern;
    memcpy(logbook.points[i], points, sizeof(logbook.points[i]));
}

static int view_width(void)
{
    int scaled = 128 << (editor.size + editor.zoom);
    return scaled < 512 ? scaled : 512;
}

static int view_height(void)
{
    return editor.zoom ? 256 : 128;
}

void draw_texture_buffer(TextureList *list, unsigned index, float x, float y,
                         float priority, unsigned flags)
{
    int i = logbook.draws++;
    assert(list == &canvas && flags == 32 && i < 4);
    assert(x == CENTER_X - view_width() / 2 &&
           y == CENTER_Y - view_height() / 2);
    logbook.layers[i] = index;
    logbook.depth[i] = priority;
}

void njDrawSprite2D(TextureSprite *sprite, int frame, float depth,
                    unsigned flags)
{
    assert(editor.zoom && !frame && !sprite->angle);
    assert(sprite->sx == 1 && sprite->sy == 1);
    assert(sprite->frame->width == view_width() &&
           sprite->frame->height == view_height());
    logbook.frame = *sprite->frame;
    ++logbook.sprites;
    draw_texture_buffer(sprite->list, logbook.frame.texture, sprite->x,
                        sprite->y, depth, flags);
}

void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags)
{
    assert(depth == -2.5F && color == OUTLINE_COLOR && !flags);
    assert(left == CENTER_X - view_width() / 2 + logbook.borders &&
           right == 640 - left);
    assert(top == CENTER_Y - view_height() / 2 + logbook.borders &&
           bottom == 384 - top);
    ++logbook.borders;
}

void position_sprites(SpriteList *list, float x, float y, float depth)
{
    assert(depth == -2);
    logbook.cx = x;
    logbook.cy = y;
    logbook.cursor = list;
}

void draw_sprites(TextureList *textures, SpriteList *list)
{
    assert(textures == &markedit_00_set_000 && list == logbook.cursor);
    assert(list == (editor.mode == BRUSH_PAINT ? &brush : &eraser));
}

static void render(const char *layers)
{
    int i;
    editor_draw_brush(&editor);
    assert(logbook.filtering == 2 && logbook.screens == 1);
    assert(logbook.borders == 1 << editor.zoom);
    assert(logbook.controls == (editor.mode == BRUSH_ERASE ? 1 : 2));
    assert(logbook.draws == (int)strlen(layers));
    assert(logbook.sprites == (editor.zoom ? logbook.draws : 0));
    for (i = 0; layers[i]; ++i) {
        int index = layers[i] - '0';
        float depth = index == CANVAS_WORK
                          ? preview_depth[editor.work_layer] + 0.5F
                          : preview_depth[index];
        assert(logbook.layers[i] == (unsigned)index &&
               logbook.depth[i] == depth);
    }
}

static void expect_vertex(int fill, int vertex, float x, float y)
{
    assert(logbook.points[fill][vertex].x == x &&
           logbook.points[fill][vertex].y == y);
}

/* the canvas pixel where a window visible pixels wide starts. the window
 * centers on pixel unless that would take it past either edge of extent */
static int window_origin(int pixel, int visible, int extent)
{
    int start = pixel - visible / 2;
    if (start < 0) {
        return 0;
    }
    return start > extent - visible ? extent - visible : start;
}

static void check_view(int size, int zoom, int mode)
{
    int i, j;
    int scale = 1 << zoom;
    int w = 128 << size;
    int h = 128;
    for (i = 0; i <= 8; ++i) {
        for (j = 0; j <= 8; ++j) {
            int px = i * w / 8, py = j * h / 8;
            int width, height, left, top;
            reset(mode, 0, 0, zoom);
            editor.size = size;
            editor.x = CENTER_X - w / 2 + px;
            editor.y = CENTER_Y - h / 2 + py;
            render(mode == BRUSH_PAINT ? "2013" : "213");
            width = view_width() / scale;
            height = view_height() / scale;
            left = window_origin(px, width, w);
            top = window_origin(py, height, h);
            assert(logbook.cx ==
                   CENTER_X - view_width() / 2 + (px - left) * scale);
            assert(logbook.cy ==
                   CENTER_Y - view_height() / 2 + (py - top) * scale);
            if (zoom) {
                assert(logbook.frame.u1 == left * 256 / w);
                assert(logbook.frame.u2 == (left + width) * 256 / w);
                assert(logbook.frame.v1 == top * 256 / h);
                assert(logbook.frame.v2 == (top + height) * 256 / h);
            }
        }
    }
}

int main(void)
{
    static const unsigned mask[3] = {0x8020, 0xa0a0, 0xa5a5};
    int i, zoom;
    for (i = 0; i < 3; ++i) {
        for (zoom = 0; zoom < 3; ++zoom) {
            check_view(i, zoom, BRUSH_PAINT);
            check_view(i, zoom, BRUSH_ERASE);
        }
    }
    reset(BRUSH_PAINT, 2, 1, 0);
    render("2013");
    assert(logbook.copies == 1 && logbook.from == CANVAS_WORK &&
           logbook.to == 0);
    assert(editor.work_layer == 1 && logbook.uploads == 2);
    assert(logbook.upload[0] == 0 && logbook.upload[1] == CANVAS_WORK);
    assert(logbook.fills == 4 && !logbook.fans);
    assert(!logbook.color[0] && logbook.pattern[0] == 0xffff);
    expect_vertex(0, 0, 0, 0);
    expect_vertex(0, 1, 512, 128);
    for (i = 0; i < 3; ++i) {
        assert(logbook.color[i + 1] == editor.point.color &&
               logbook.pattern[i + 1] == mask[i]);
        expect_vertex(i + 1, 0, 36 + i, 41 + i);
        expect_vertex(i + 1, 1, 44 - i, 49 - i);
    }
    assert(logbook.cursor == &brush && logbook.cx == CENTER_X &&
           logbook.cy == CENTER_Y);

    reset(BRUSH_PAINT, 2, 2, 2);
    render("2013");
    assert(!logbook.copies && logbook.uploads == 1 &&
           logbook.upload[0] == CANVAS_WORK);
    assert(logbook.fans == 3 && logbook.fills == 3);
    for (i = 0; i < 3; ++i) {
        assert(logbook.color[i] == editor.point.color &&
               logbook.pattern[i] == mask[i]);
        expect_vertex(i, 0, 17 + i, 22 + i);
        expect_vertex(i, 1, 23 - i, 22 + i);
        expect_vertex(i, 2, 44 - i, 41 + i);
        expect_vertex(i, 3, 44 - i, 49 - i);
        expect_vertex(i, 4, 36 + i, 49 - i);
        expect_vertex(i, 5, 17 + i, 28 - i);
    }
    assert(logbook.frame.u1 == 96 && logbook.frame.u2 == 160);
    assert(logbook.frame.v1 == 64 && logbook.frame.v2 == 192);
    assert(logbook.cx == CENTER_X && logbook.cy == CENTER_Y);

    reset(BRUSH_ERASE, 4, 1, 1);
    editor.x = 72;
    editor.y = 132;
    render("213");
    assert(logbook.copies == 1 && logbook.from == CANVAS_WORK &&
           logbook.to == 0);
    assert(logbook.fills == 1 && !logbook.fans);
    assert(!logbook.color[0] && logbook.pattern[0] == 0xffff);
    expect_vertex(0, 0, 36, 41);
    expect_vertex(0, 1, 44, 49);
    assert(logbook.frame.u1 == 0 && logbook.frame.u2 == 128);
    assert(logbook.frame.v1 == 0 && logbook.frame.v2 == 256);
    assert(logbook.cursor == &eraser && logbook.cx == 80 && logbook.cy == 72);

    reset(BRUSH_ERASE, 4, 2, 2);
    editor.work_layer = 1;
    editor.previous.x = 60;
    editor.x = 574;
    editor.y = 254;
    render("203");
    assert(logbook.fans == 1 && !logbook.color[0] &&
           logbook.pattern[0] == 0xffff);
    expect_vertex(0, 0, 36, 41);
    expect_vertex(0, 1, 57, 22);
    expect_vertex(0, 2, 63, 22);
    expect_vertex(0, 3, 63, 28);
    expect_vertex(0, 4, 44, 49);
    expect_vertex(0, 5, 36, 49);
    assert(logbook.frame.u1 == 192 && logbook.frame.u2 == 256);
    assert(logbook.frame.v1 == 128 && logbook.frame.v2 == 256);
    assert(logbook.cx == 568 && logbook.cy == 312);

    /* a fan's corner order depends on which quadrant around editor.point
     * holds editor.previous. the strokes above cover the two upper
     * quadrants, and these two the lower */
    reset(BRUSH_ERASE, 4, 2, 0);
    editor.previous.y = 65;
    render("213");
    assert(logbook.fans == 1);
    expect_vertex(0, 0, 17, 62);
    expect_vertex(0, 1, 36, 41);
    expect_vertex(0, 2, 44, 41);
    expect_vertex(0, 3, 44, 49);
    expect_vertex(0, 4, 23, 68);
    expect_vertex(0, 5, 17, 68);

    reset(BRUSH_PAINT, 2, 2, 0);
    editor.previous.x = 60;
    editor.previous.y = 65;
    editor.point.mask = 3;
    render("2013");
    assert(logbook.fans == 3);
    assert(logbook.pattern[0] == 0xa5a5 && logbook.pattern[1] == 0xffff &&
           logbook.pattern[2] == 0xffff);
    expect_vertex(0, 0, 36, 41);
    expect_vertex(0, 1, 44, 41);
    expect_vertex(0, 2, 63, 62);
    expect_vertex(0, 3, 63, 68);
    expect_vertex(0, 4, 57, 68);
    expect_vertex(0, 5, 36, 49);

    /* a stroke that doesn't move fills a rectangle in each pass, not a fan.
     * each pass shrinks the rectangle until it is one pixel wide */
    reset(BRUSH_PAINT, 2, 2, 0);
    editor.point.radius = 1;
    editor.previous = editor.point;
    render("2013");
    assert(!logbook.fans && logbook.fills == 3);
    expect_vertex(0, 0, 39, 44);
    expect_vertex(0, 1, 41, 46);
    expect_vertex(2, 0, 40, 45);
    expect_vertex(2, 1, 41, 46);

    reset(BRUSH_ERASE, 4, 0, 0);
    render("213");
    assert(!logbook.fills && !logbook.copies);
    assert(logbook.uploads == 1 && logbook.upload[0] == CANVAS_WORK);

    reset(BRUSH_ERASE, 3, 0, 0);
    render("13");
    assert(logbook.copies == 1 && logbook.to == CANVAS_WORK &&
           logbook.from == 0);
    assert(logbook.regions == 1 && !logbook.fills && !logbook.clears);
    reset(BRUSH_PAINT, 3, 0, 0);
    render("013");
    assert(logbook.clears == 1 && !logbook.copies && !logbook.fills);
    reset(BRUSH_TOOLS, 0, 0, 0);
    render("2013");
    assert(!logbook.cursor && !logbook.fills && !logbook.uploads);
    return 0;
}
