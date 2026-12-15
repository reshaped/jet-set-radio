#include "runtime.h"
#include "draw/sprites.h"
#include "draw/screen.h"
#include "draw/ninja_state.h"
#include "ninja_memory.h"
#include "timing.h"
#include "task/sliding_panel.h"

void njSetAspect(float x, float y);

enum PanelStateId {
    PANEL_INIT = 0,
    PANEL_SLIDE_IN = 1,
    PANEL_HOLD = 2,
    PANEL_SLIDE_OUT = 3
};

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
/* the depth of the frame and the black backing, and the picture's */
#define FRAME_DEPTH (-1.001F)
#define PICTURE_DEPTH (-1)
/* a top or bottom frame quad's width. the frame draws twice, side by side,
 * to span the screen */
#define FRAME_WIDTH 512

void start_panel(int direction, int hold_ticks, int texture, int edge)
{
#ifdef NONMATCHING
    if (direction < 0 || direction >= PANEL_DIRECTIONS || texture < 0 ||
        texture >= PANEL_TEXTURES || edge < 0 || edge >= PANEL_EDGES) {
        return;
    }
#endif
    if (panel.direction == PANEL_INACTIVE) {
        panel.state = PANEL_INIT;
        panel.direction = direction;
        panel.hold_ticks = hold_ticks;
        panel.texture = texture;
        panel.edge = edge;
        panel.offset = panel_start[direction];
        panel.target = panel_end[direction];
        /* a random frame. the port takes rand's top two bits, which picks
         * the same frame as the original's float math */
#ifdef NONMATCHING
        panel.frame = ((unsigned)rand() >> 13) & 3U;
#else
        panel.frame = (int)(rand() / RAND_RANGE * PANEL_FRAMES);
#endif
    }
}

int panel_direction(void)
{
    return panel.direction;
}

/* with copy propagation off, CodeWarrior reads inactive where the code names
 * it. with common subexpressions off, until draw_sliding_panel ends, each
 * expression is computed where it is written */
#pragma opt_propagation off
#pragma opt_common_subs off
void update_sliding_panel(void)
{
    RenderScreen screen;
    int inactive = PANEL_INACTIVE;

    if (panel.direction == inactive) {
        return;
    }
    switch (panel.state) {
    case PANEL_INIT:
        panel.step =
            (panel_end[panel.direction] - panel_start[panel.direction]) /
            GAME_TICKS_PER_SECOND;
        panel.target = panel_end[panel.direction];
        panel.state = PANEL_SLIDE_IN;
        break;
    case PANEL_SLIDE_IN:
        slide_panel();
        adjust_panel_screen();
        if (panel.offset == panel.target) {
            panel.state = PANEL_HOLD;
        }
        break;
    case PANEL_HOLD:
        if (--panel.hold_ticks < 0) {
            panel.step = -panel.step;
            panel.target = panel_start[panel.direction];
            panel.state = PANEL_SLIDE_OUT;
        }
        break;
    case PANEL_SLIDE_OUT:
        slide_panel();
        adjust_panel_screen();
        if (panel.offset == panel.target) {
            init_game_screen(&screen, 450, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            njSetScreen(&screen);
            panel.direction = PANEL_INACTIVE;
        }
        break;
    }
}

#pragma opt_propagation reset

/* panel_quads[panel.direction * 3 + i] */
#define PANEL_QUAD(i)                                                          \
    panel_quads[(panel.direction << 1) + (unsigned)panel.direction + (i)]

#define OFFSET_QUAD(axis, amount)                                              \
    do {                                                                       \
        float delta = amount;                                                  \
        points[0].axis += delta;                                               \
        points[1].axis += delta;                                               \
        points[2].axis += delta;                                               \
        points[3].axis += delta;                                               \
    } while (0)

void draw_sliding_panel(void)
{
    SpritePoint points[4];
    PanelColors white = panel_white;
    PanelColors black = panel_black;
    Polygon2D polygon = panel_polygon;
    PanelTextures textures = panel_textures;

    if (panel.direction == PANEL_INACTIVE) {
        return;
    }
    njControl3D(0);
    polygon.points = points;
    polygon.colors = white.value;
    njMemCopy(points, PANEL_QUAD(0), sizeof(points));
    njSetTextureNumG(textures.id[2]);
    switch (panel.direction) {
    case PANEL_FROM_LEFT:
    case PANEL_FROM_RIGHT:
        OFFSET_QUAD(x, panel.offset);
        polygon.uv = panel_horizontal_frames[panel.frame];
        njDrawPolygon2D(&polygon, 4, FRAME_DEPTH,
                        NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
        break;
    case PANEL_FROM_TOP:
    case PANEL_FROM_BOTTOM:
        OFFSET_QUAD(y, panel.offset);
        polygon.uv = panel_vertical_frames[panel.frame];
        njDrawPolygon2D(&polygon, 4, FRAME_DEPTH,
                        NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
        OFFSET_QUAD(x, FRAME_WIDTH);
        njDrawPolygon2D(&polygon, 4, FRAME_DEPTH,
                        NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
        break;
    }
    njMemCopy(points, PANEL_QUAD(1), sizeof(points));
    switch (panel.direction) {
    case PANEL_FROM_LEFT:
    case PANEL_FROM_RIGHT:
        OFFSET_QUAD(x, panel.offset);
        polygon.uv = panel_horizontal_edges[panel.edge];
        break;
    case PANEL_FROM_TOP:
    case PANEL_FROM_BOTTOM:
        OFFSET_QUAD(y, panel.offset);
        polygon.uv = panel_vertical_edges[panel.edge];
        break;
    }
    njSetTextureNumG(textures.id[panel.texture]);
    njDrawPolygon2D(&polygon, 4, PICTURE_DEPTH, NJD_USE_TEXTURE | NJD_FILL);
    njMemCopy(points, PANEL_QUAD(2), sizeof(points));
    polygon.colors = black.value;
    switch (panel.direction) {
    case PANEL_FROM_LEFT:
    case PANEL_FROM_RIGHT:
        OFFSET_QUAD(x, panel.offset);
        break;
    case PANEL_FROM_TOP:
    case PANEL_FROM_BOTTOM:
        OFFSET_QUAD(y, panel.offset);
        break;
    }
    njDrawPolygon2D(&polygon, 4, FRAME_DEPTH, NJD_FILL);
    njSetScreen(&panel.screen);
    njSetAspect(panel.aspect_x, panel.aspect_y);
}

#pragma opt_common_subs reset
void reset_panel_screen(void)
{
    panel.screen.w = SCREEN_WIDTH;
    panel.screen.h = SCREEN_HEIGHT;
    panel.screen.cx = SCREEN_WIDTH / 2;
    panel.screen.cy = SCREEN_HEIGHT / 2;
    panel.aspect_x = 1;
    panel.aspect_y = 1;
}

void adjust_panel_screen(void)
{
    switch (panel.direction) {
    case PANEL_FROM_LEFT:
        if (panel.offset <= 0) {
            reset_panel_screen();
            break;
        }
        panel.screen.w = SCREEN_WIDTH - panel.offset;
        panel.screen.h = SCREEN_HEIGHT;
        panel.screen.cx = panel.screen.w * 0.5F + panel.offset;
        panel.screen.cy = SCREEN_HEIGHT / 2;
        panel.aspect_x = panel.screen.w / SCREEN_WIDTH;
        panel.aspect_y = 1;
        break;
    case PANEL_FROM_RIGHT:
        if (panel.offset >= 0) {
            reset_panel_screen();
            break;
        }
        panel.screen.w = SCREEN_WIDTH + panel.offset;
        panel.screen.h = SCREEN_HEIGHT;
        panel.screen.cx = panel.screen.w * 0.5F;
        panel.screen.cy = SCREEN_HEIGHT / 2;
        panel.aspect_x = panel.screen.w / SCREEN_WIDTH;
        panel.aspect_y = 1;
        break;
    case PANEL_FROM_TOP:
        if (panel.offset <= 0) {
            reset_panel_screen();
            break;
        }
        panel.screen.w = SCREEN_WIDTH;
        panel.screen.h = SCREEN_HEIGHT - panel.offset;
        panel.screen.cx = SCREEN_WIDTH / 2;
        panel.screen.cy = panel.screen.h * 0.5F + panel.offset;
        panel.aspect_x = 1;
        panel.aspect_y = panel.screen.h / SCREEN_HEIGHT;
        break;
    case PANEL_FROM_BOTTOM:
        if (panel.offset >= 0) {
            reset_panel_screen();
            break;
        }
        panel.screen.w = SCREEN_WIDTH;
        panel.screen.h = SCREEN_HEIGHT + panel.offset;
        panel.screen.cx = SCREEN_WIDTH / 2;
        panel.screen.cy = panel.screen.h * 0.5F;
        panel.aspect_x = 1;
        panel.aspect_y = panel.screen.h / SCREEN_HEIGHT;
        break;
    }
}

void slide_panel(void)
{
    panel.offset += panel.step;
    if (panel.step > 0) {
        if (panel.offset > panel.target) {
            panel.offset = panel.target;
        }
    } else {
        if (panel.offset < panel.target) {
            panel.offset = panel.target;
        }
    }
}
