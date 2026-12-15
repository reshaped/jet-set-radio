#include "editor/editor_message.h"
#include "editor/editor2d.h"
#include "draw/sprites.h"
#include "editor/editor_draw_ui.h"
#include "draw/texture_paint.h"

#define CLIP(x, n) REGION_MIN(REGION_MAX(0.0F, x), n)

#define DRAW_LAYER(index, z)                                                   \
    do {                                                                       \
        if (zoom == 1.0F) {                                                    \
            draw_texture_buffer(editor->canvas, index, x, y, z, 32);           \
        } else {                                                               \
            frame.texture = index;                                             \
            njDrawSprite2D(&sprite, 0, z, 32);                                 \
        }                                                                      \
    } while (0)

void editor_draw_brush_exit(Editor2D *editor)
{
    RenderScreen screen = editor_brush_preview_screen;
    TextureFrame frame;
    TextureSprite sprite;
    EditorMessage options;
    unsigned i, j, other;
    float depth;
    int offset;
    float sx, sy;
    float x, y;
    float zoom = editor_zoom[editor->zoom];
    float px, py;
    float w, h;
    float cx, cy;
    float half_x, half_y;
    float u, v;
    float left, top;
    float bottom, right;
    float width, height;

    /* the window on the canvas that editor_draw_brush shows */
    sx = zoom * preview_width[editor->size];
    sy = zoom * preview_height[editor->size];
    width = REGION_MIN(sx, BRUSH_VIEW_WIDTH);
    height = REGION_MIN(sy, BRUSH_VIEW_HEIGHT);
    cx = width * 0.5F;
    cy = height * 0.5F;
    x = BRUSH_VIEW_X - cx;
    y = BRUSH_VIEW_Y - cy;
    px = editor->x - preview_x[editor->size];
    py = editor->y - preview_y[editor->size];
    w = graffiti_width[editor->size];
    h = graffiti_height[editor->size];
    half_x = w / (sx / width) * 0.5F;
    half_y = h / (sy / height) * 0.5F;
    left = px - half_x;
    top = py - half_y;
    right = px + half_x;
    bottom = py + half_y;
    u = 256 / w;
    v = 256 / h;
    if (px < half_x) {
        right = half_x * 2;
        left = 0;
    }
    if (px > w - half_x) {
        left = w;
        right = w;
        left -= half_x * 2;
    }
    if (py < half_y) {
        bottom = half_y * 2;
        top = 0;
    }
    if (py > h - half_y) {
        top = h;
        bottom = h;
        top -= half_y * 2;
    }

    frame.width = width;
    frame.height = height;
    frame.cx = 0;
    frame.cy = 0;
    left *= u;
    frame.u1 = CLIP(left, 256);
    top *= v;
    frame.v1 = CLIP(top, 256);
    frame.u2 = CLIP(right * u, 256);
    frame.v2 = CLIP(bottom * v, 256);
    frame.attr = 0;
    sprite.list = editor->canvas;
    sprite.frame = &frame;
    sprite.angle = 0;
    sprite.sx = 1;
    sprite.sy = 1;
    sprite.x = x;
    sprite.y = y;

    njSetScreen(&screen);
    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767.0F);
    DRAW_EDITOR_SPRITES(editor_dialog_frame, 0, 0, -32766.0F);
    njTextureFilterMode(0);
    if (editor->previous_mode == BRUSH_ERASE) {
        depth = preview_depth[editor->work_layer] + 0.5F;
        DRAW_LAYER(CANVAS_WORK, depth);
        other = !editor->work_layer;
        depth = preview_depth[other];
        njControl3D(0);
        DRAW_LAYER(other, depth);
    } else {
        depth = preview_depth[editor->work_layer] + 0.5F;
        DRAW_LAYER(CANVAS_WORK, depth);
        for (i = 0; i < PAINT_LAYERS; ++i) {
            depth = preview_depth[i];
            njControl3D(0);
            DRAW_LAYER(i, depth);
        }
    }
    DRAW_LAYER(CANVAS_LETTERS, preview_depth[CANVAS_LETTERS]);
    for (j = 0; j < zoom; ++j) {
        draw_rectangle(x + j, y + j, x + width - j, y + height - j, -2.5F,
                       OUTLINE_COLOR, 0);
    }
    njTextureFilterMode(1);

    set_text_font(0);
    offset = plain_full_width(EDITOR_LABEL(LABEL_EXIT_TITLE)) / 2;
    draw_plain_text(TITLE_X - offset, TITLE_Y, -2.0F,
                    EDITOR_LABEL(LABEL_EXIT_TITLE));
    options[0] = editor_message_label(LABEL_EXIT_LINES);
    options[1] = editor_message_label(LABEL_EXIT_LINES + 1);
    options[2] = editor_message_label(LABEL_EXIT_LINES + 2);
    options[3] = editor_message_label(LABEL_EXIT_LINES + 3);
    options[4] = 0;
    options[5] = 0;
    switch (editor->choice) {
    case EDITOR_YES:
        editor_draw_message(options, MESSAGE_LEFT);
        break;
    case EDITOR_NO:
        editor_draw_message(options, MESSAGE_RIGHT);
        break;
    }
}
