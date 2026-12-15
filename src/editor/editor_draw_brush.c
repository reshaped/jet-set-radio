#include "editor/editor2d.h"
#include "draw/sprites.h"
#include "editor/editor_draw_ui.h"
#include "system/member_offset.h"
#include "task/stack.h"
#include "draw/texture_paint.h"

#define CLIP(x, n) REGION_MIN(REGION_MAX(0.0F, x), n)

/* the sample this one joins from: point itself on a stroke's first sample,
 * previous after it. the shifts and add make count * sizeof(BrushPoint) */
#define LAST_POINT(editor, count)                                              \
    ((BrushPoint *)((char *)(editor) +                                         \
                    ((((count) << 2) + (unsigned)(count)) << 2) +              \
                    MEMBER_OFFSET(Editor2D, point) - sizeof(BrushPoint)))

/* fan takes the six corners round the band the brush's square sweeps between
 * the two samples. they run in order from a top-left corner */
#define SWEEP_FAN(fan)                                                         \
    do {                                                                       \
        if (x0 < x1) {                                                         \
            fan[0].x = left0;                                                  \
            fan[0].y = top0;                                                   \
            fan[2].x = right1;                                                 \
            fan[2].y = top1;                                                   \
            fan[3].x = right1;                                                 \
            fan[3].y = bottom1;                                                \
            fan[5].x = left0;                                                  \
            fan[5].y = bottom0;                                                \
            if (y0 < y1) {                                                     \
                fan[1].x = right0;                                             \
                fan[1].y = top0;                                               \
                fan[4].x = left1;                                              \
                fan[4].y = bottom1;                                            \
            } else {                                                           \
                fan[1].x = left1;                                              \
                fan[1].y = top1;                                               \
                fan[4].x = right0;                                             \
                fan[4].y = bottom0;                                            \
            }                                                                  \
        } else {                                                               \
            fan[0].x = left1;                                                  \
            fan[0].y = top1;                                                   \
            fan[2].x = right0;                                                 \
            fan[2].y = top0;                                                   \
            fan[3].x = right0;                                                 \
            fan[3].y = bottom0;                                                \
            fan[5].x = left1;                                                  \
            fan[5].y = bottom1;                                                \
            if (y0 < y1) {                                                     \
                fan[1].x = left0;                                              \
                fan[1].y = top0;                                               \
                fan[4].x = right1;                                             \
                fan[4].y = bottom1;                                            \
            } else {                                                           \
                fan[1].x = right1;                                             \
                fan[1].y = top1;                                               \
                fan[4].x = left0;                                              \
                fan[4].y = bottom0;                                            \
            }                                                                  \
        }                                                                      \
    } while (0)

#define BRUSH_RECTANGLES                                                       \
    x0 = last->x;                                                              \
    y0 = last->y;                                                              \
    x1 = point->x;                                                             \
    y1 = point->y;                                                             \
    radius0 = last->radius;                                                    \
    left0 = x0 - radius0;                                                      \
    top0 = y0 - radius0;                                                       \
    right0 = x0 + radius0;                                                     \
    bottom0 = y0 + radius0;                                                    \
    radius1 = point->radius;                                                   \
    left1 = x1 - radius1;                                                      \
    top1 = y1 - radius1;                                                       \
    right1 = x1 + radius1;                                                     \
    bottom1 = y1 + radius1

#define SHRINK(a, b)                                                           \
    {                                                                          \
        if ((a) + 1 < (b))                                                     \
            (a) += 1;                                                          \
        if ((b) - 1 > (a))                                                     \
            (b) -= 1;                                                          \
    }

#define DRAW_LAYER(index, depth)                                               \
    do {                                                                       \
        if (zoom == 1)                                                         \
            draw_texture_buffer(editor->canvas, (index), x, y, (depth), 32);   \
        else {                                                                 \
            frame.texture = (index);                                           \
            njDrawSprite2D(&sprite, 0, (depth), 32);                           \
        }                                                                      \
    } while (0)

#ifdef __MWERKS__
/* CodeWarrior inlines calls up to 8 deep from here to the file's end */
#pragma inline_depth(8)
/* fill_texture_fan's type without its last two parameters, color and
 * pattern. SH passes the first four in R4 to R7, and the rest on the stack.
 * fill_brush_fan pushes those two itself, then calls through this type */
typedef void (*FanCall)(TextureList *, unsigned, SpritePoint *, unsigned);

static inline FanCall brush_fan_call(void)
{
    register FanCall fn;
    /* clang-format off */
    asm { MOV.L fill_texture_fan, fn }
    /* clang-format on */
    return fn;
}

/* CodeWarrior addresses locals from R15, which the two pushes move down two
 * words. until the pop, a local's address comes out two words low, the size
 * of a SpritePoint. fan + 1 adds them back */
#define fill_brush_fan(editor, fan, color, pattern)                            \
    do {                                                                       \
        push_int_argument(pattern);                                            \
        push_int_argument(color);                                              \
        brush_fan_call()((editor)->canvas, CANVAS_WORK, (fan) + 1, 6);         \
        pop_argument_pair();                                                   \
    } while (0)
#else
static inline void fill_brush_fan(Editor2D *editor, SpritePoint *fan,
                                  unsigned color, unsigned pattern)
{
    fill_texture_fan(editor->canvas, CANVAS_WORK, fan, 6, color, pattern);
}
#endif

void editor_draw_brush(Editor2D *editor)
{
    RenderScreen screen = editor_brush_canvas_screen;
    TextureFrame frame;
    TextureSprite sprite;
    unsigned i, samples;
    float scaled_width, sx, sy;
    int mode;
    float zoom = editor_zoom[editor->zoom];
    float x, y;
    float px, py;
    float w, h;
    float u, v;
    float x0, y0, x1, y1;
    float left0, top0, right0, bottom0;
    float cx, cy, end_x, end_y;
    float half_x, half_y;
    float left, top;
    float right, bottom;

    float edge, layer_depth;
    float left1, top1, right1, bottom1;
    float lower, outer;
    float right_uv, bottom_uv;
    float width, height;

    /* the brush's window on the canvas. where the canvas's edges keep it from
     * centering on the brush, the cursor moves off its center. size is the tag
     * size's byte offset into each table below, int or float alike */
    unsigned size = editor->size * sizeof(int);
    sx = zoom * *(int *)((char *)preview_width + size);
    sy = zoom * *(int *)((char *)preview_height + size);
    scaled_width = sx;
    width = REGION_MIN(sx, BRUSH_VIEW_WIDTH);
    height = REGION_MIN(sy, BRUSH_VIEW_HEIGHT);
    cx = width * 0.5F;
    cy = height * 0.5F;
    x = BRUSH_VIEW_X;
    y = BRUSH_VIEW_Y;
    px = editor->x - *(float *)((char *)preview_x + size);
    py = editor->y - *(float *)((char *)preview_y + size);
    w = *(int *)((char *)graffiti_width + size);
    h = *(int *)((char *)graffiti_height + size);
    half_x = w / (scaled_width / width) * 0.5F;
    half_y = h / (sy / height) * 0.5F;
    x -= cx;
    y -= cy;
    left = px - half_x;
    top = py - half_y;
    right = px + half_x;
    bottom = py + half_y;
    u = 256 / w;
    v = 256 / h;
    njTextureFilterMode(0);
    njSetScreen(&screen);
    if (px < half_x) {
        right = half_x * 2;
        cx = px * zoom;
        left = 0;
    }
    if (px > w - half_x) {
        left = w;
        end_x = width;
        right = w;
        left -= half_x * 2;
        cx = end_x - (w - px) * zoom;
    }
    if (py < half_y) {
        bottom = half_y * 2;
        cy = py * zoom;
        top = 0;
    }
    if (py > h - half_y) {
        top = h;
        end_y = height;
        bottom = h;
        top -= half_y * 2;
        cy = end_y - (h - py) * zoom;
    }
    frame.width = width;
    frame.height = height;
    frame.cx = 0;
    frame.cy = 0;
    left *= u;
    frame.u1 = CLIP(left, 256);
    top *= v;
    frame.v1 = CLIP(top, 256);
    right_uv = right * u;
    frame.u2 = CLIP(right_uv, 256);
    bottom_uv = bottom * v;
    frame.v2 = CLIP(bottom_uv, 256);
    frame.attr = 0;
    sprite.list = editor->canvas;
    sprite.frame = &frame;
    sprite.angle = 0;
    sprite.sx = 1;
    sprite.sy = 1;
    sprite.x = x;
    sprite.y = y;

    switch (editor->stroke) {
    case STROKE_PAINT:
        /* a stroke's first sample commits the last stroke's paint to its
         * layer. CANVAS_WORK then starts empty, for the current layer */
        if (editor->point_count == 1) {
            TextureList *canvas = editor->canvas;
            copy_texture_nonzero(canvas, editor->work_layer, canvas,
                                 CANVAS_WORK, 0, 0, w, h);
            upload_texture_buffer(editor->canvas, editor->work_layer);
            fill_texture_rectangle(editor->canvas, CANVAS_WORK, 0, 0, w, h, 0,
                                   0xffff);
            editor->work_layer = editor->layer;
        }
        samples = editor->point_count;
        if (samples >= 1) {
            BrushMasks masks;
            SpritePoint fan[6];
            BrushPoint *point = &editor->point;
            BrushPoint *last = LAST_POINT(editor, samples);
            unsigned i, off;
            float radius0, radius1;
            BRUSH_RECTANGLES;
            /* pass i paints with masks.pattern[mask][i]. the shifts and adds
             * make the row's byte offset, mask * 12, as the original's code
             * does */
            masks = editor_brush_masks;
            i = 0;
            off = 0;
            do {
                unsigned mask = point->mask;
                unsigned pattern =
                    *(unsigned *)((char *)masks.pattern +
                                  (((mask << 1) + (unsigned)mask) << 2) + off);
                if (x0 == x1 && y0 == y1) {
                    fill_texture_rectangle(editor->canvas, CANVAS_WORK, left1,
                                           top1, right1, bottom1, point->color,
                                           pattern);
                } else {
                    SWEEP_FAN(fan);
                    fill_brush_fan(editor, fan, point->color, pattern);
                }
                SHRINK(left0, right0);
                SHRINK(top0, bottom0);
                SHRINK(left1, right1);
                SHRINK(top1, bottom1);
                ++i;
                off += sizeof(unsigned);
            } while (i < BRUSH_PASSES);
        }
        upload_texture_buffer(editor->canvas, CANVAS_WORK);
        break;
    case STROKE_ERASE:
        /* a stroke's first sample commits the last stroke to its layer.
         * while erasing, CANVAS_WORK holds the whole layer, so the copy takes
         * every pixel */
        if (editor->point_count == 1) {
            TextureList *canvas = editor->canvas;
            copy_texture_region(canvas, editor->work_layer, canvas, CANVAS_WORK,
                                0, 0, w, h);
            upload_texture_buffer(editor->canvas, editor->work_layer);
        }
        samples = editor->point_count;
        if (samples >= 1) {
            SpritePoint fan[6];
            float x0, y0, x1, y1;
            float left0, top0, right0, bottom0;
            float bottom1, right1, left1, top1;
            BrushPoint *point = &editor->point;
            BrushPoint *last = LAST_POINT(editor, samples);
            float radius0, radius1;
            BRUSH_RECTANGLES;
            if (x0 == x1 && y0 == y1) {
                fill_texture_rectangle(editor->canvas, CANVAS_WORK, left1, top1,
                                       right1, bottom1, 0, 0xffff);
            } else {
                SWEEP_FAN(fan);
                fill_brush_fan(editor, fan, 0, 0xffff);
            }
        }
        upload_texture_buffer(editor->canvas, CANVAS_WORK);
        break;
    }

    /* CANVAS_WORK draws just in front of its layer. while erasing it stands
     * in for the layer, which isn't drawn. an undo starts CANVAS_WORK over
     * instead of drawing it */
    if (editor->mode == BRUSH_ERASE) {
        unsigned i;
        float depth;
        if (editor->stroke == STROKE_UNDO) {
            TextureList *canvas = editor->canvas;
            copy_texture_region(canvas, CANVAS_WORK, canvas, editor->work_layer,
                                0, 0, w, h);
            upload_texture_region(editor->canvas, CANVAS_WORK, 0, 0, w, h);
        } else {
            depth = preview_depth[editor->work_layer] + 0.5F;
            DRAW_LAYER(CANVAS_WORK, depth);
        }
        i = !editor->work_layer;
        {
            float depth = preview_depth[i];
            njControl3D(0);
            DRAW_LAYER(i, depth);
        }
    } else {
        unsigned byte_offset;
        if (editor->stroke == STROKE_UNDO) {
            clear_texture_buffer(editor->canvas, CANVAS_WORK);
        } else {
            float depth = preview_depth[editor->work_layer] + 0.5F;
            DRAW_LAYER(CANVAS_WORK, depth);
        }
        i = 0;
        byte_offset = 0;
        do {
            layer_depth = *(float *)((char *)preview_depth + byte_offset);
            njControl3D(0);
            DRAW_LAYER(i, layer_depth);
            ++i;
            byte_offset += sizeof(float);
        } while (i < PAINT_LAYERS);
    }
    DRAW_LAYER(CANVAS_LETTERS, preview_depth[CANVAS_LETTERS]);
    edge = 0;
    if (zoom > 0) {
        unsigned outline = OUTLINE_COLOR;
        lower = y + height;
        outer = x + width;
        do {
            draw_rectangle(x + edge, y + edge, outer - edge, lower - edge,
                           -2.5F, outline, 0);
            ++edge;
        } while (edge < zoom);
    }
    mode = editor->mode;
    if (mode == BRUSH_ERASE) {
        if (zoom == 1) {
            cx = editor->x;
            cy = editor->y;
        } else {
            cx += x;
            cy += y;
        }
        DRAW_EDITOR_SPRITES(editor_erase_cursor, cx, cy, -2);
    } else if (mode == BRUSH_PAINT) {
        if (zoom == 1) {
            cx = editor->x;
            cy = editor->y;
        } else {
            cx += x;
            cy += y;
        }
        DRAW_EDITOR_SPRITES(editor_paint_cursor, cx, cy, -2);
    }
    njTextureFilterMode(1);
}
