/* the grid fade covers or reveals the screen through a 20 by 20 grid of vertex
 * colors. a brush follows a path over the grid and paints the points within its
 * radius. each tick also moves every point's alpha a step */
#include "task/factories.h"
#ifndef NONMATCHING
#include "draw/matrix.h"
#endif
#include "draw/render.h"
#include "draw/grid_fade.h"
#include "draw/sprite_quad.h"
#include "draw/grid_path.h"

enum { GRID_IDLE, GRID_HOLD, GRID_REVEAL, GRID_COVER };
#define GRID_SIZE 20
#define GRID_CELLS (GRID_SIZE - 1)
#define GRID_POINTS (GRID_SIZE * GRID_SIZE)
#define GRID_END_FRAME 31
/* the brush paints GRID_SAMPLES_PER_TICK samples a tick, GRID_SAMPLE_STEP of a
 * frame apart. so its frame on the path advances 1 a tick */
#define GRID_SAMPLES_PER_TICK 10
#define GRID_SAMPLE_STEP 0.1F
#define GRID_BRUSH_RADIUS 100
#define GRID_ALPHA_STEP 9
#define GRID_Z 10
/* a point's u and v run from 0 to GRID_UV_MAX. draw_fade_tile divides them by
 * it, for 0 to 1 */
#define GRID_UV_MAX 255.0F
#define GRID_ALPHA_OPAQUE 255
/* in 1/65536 turns */
#define EIGHTH_TURN 0x2000

typedef struct {
    float x, y;
    union {
        unsigned color;
        struct {
            unsigned char blue, green, red, alpha;
        } channel;
    };
    short u, v;
} GridPoint;

static GridPoint fade_grid[GRID_POINTS];
static float grid_frame;

float floorf(float value);

void update_grid_fade(Task *);
void draw_grid_fade(Task *);
void init_grid_fade(Task *);
void destroy_grid_fade(Task *);
void init_fade_grid(GridPoint *grid, unsigned color);
void darken_grid(GridPoint *grid, GridPathMotion *motion, float frame);
void lighten_grid(GridPoint *grid, GridPathMotion *motion, float frame);
void draw_fade_grid(GridPoint *grid, TextureList *textures, int number,
                    float depth);
void draw_fade_tile(GridPoint *a, GridPoint *b, GridPoint *c, GridPoint *d,
                    TextureList *textures, int number, float depth);
void paint_fade_grid(GridPoint *grid, float x, float y, float radius,
                     unsigned color);
void increase_grid_alpha(GridPoint *grid);
void decrease_grid_alpha(GridPoint *grid);

Task *create_grid_fade(Task *parent)
{
    /* the port returns a grid fade that exists. in the original a second
     * one never returns from register_task, its ID taken */
#ifdef NONMATCHING
    Task *existing = find_task(TASK_GRID_FADE);
    if (existing) {
        return existing;
    }
#endif
    return create_task(parent, update_grid_fade, draw_grid_fade, init_grid_fade,
                       destroy_grid_fade, sizeof(GridFade), TASK_GRID_FADE,
                       TASK_WHEN_DISABLED);
}

void start_grid_fade(GridFade *fade, float step)
{
    /* the port starts every fade at frame 0. the original starts one where
     * the last fade's final tick left the frame, as update_grid_fade says */
#ifdef NONMATCHING
    grid_frame = 0;
#endif
    if (step >= 0) {
        if (fade->textures) {
            init_fade_grid(fade_grid, 0xffffff);
        } else {
            init_fade_grid(fade_grid, 0);
        }
        fade->state = GRID_COVER;
    } else {
        if (fade->textures) {
            init_fade_grid(fade_grid, 0xffffffff);
        } else {
            init_fade_grid(fade_grid, 0xff000000);
        }
        fade->state = GRID_REVEAL;
    }
}

int grid_fade_state(GridFade *fade)
{
    return fade->state;
}

void init_grid_fade(Task *task)
{
    GridFade *fade = (GridFade *)task;
    fade->state = GRID_IDLE;
    fade->textures = 0;
    fade->number = 0;
}

#pragma opt_propagation off
void update_grid_fade(Task *task)
{
    GridFade *fade = (GridFade *)task;
    int i;
    /* in the original, the tick that ends a fade also paints, from frame 0. it
     * leaves the frame at 1. the port ends the fade without painting */
    switch (fade->state) {
    case GRID_IDLE:
    case GRID_HOLD:
        break;
    case GRID_REVEAL:
        if (grid_frame >= GRID_END_FRAME) {
            grid_frame = 0;
            fade->state = GRID_IDLE;
#ifdef NONMATCHING
            break;
#endif
        }
        for (i = 0; i < GRID_SAMPLES_PER_TICK; ++i) {
            lighten_grid(fade_grid, &grid_path_motion, grid_frame);
            grid_frame += GRID_SAMPLE_STEP;
        }
        decrease_grid_alpha(fade_grid);
        break;
    case GRID_COVER:
        if (grid_frame >= GRID_END_FRAME) {
            grid_frame = 0;
            fade->state = GRID_IDLE;
#ifdef NONMATCHING
            break;
#endif
        }
        for (i = 0; i < GRID_SAMPLES_PER_TICK; ++i) {
            darken_grid(fade_grid, &grid_path_motion, grid_frame);
            grid_frame += GRID_SAMPLE_STEP;
        }
        increase_grid_alpha(fade_grid);
        break;
    }
}

#pragma opt_propagation reset
void draw_grid_fade(Task *task)
{
    GridFade *fade = (GridFade *)task;
    draw_fade_grid(fade_grid, fade->textures, fade->number, -0.2F);
}

void destroy_grid_fade(Task *task)
{
    (void)task;
}

#pragma opt_unroll_loops off
void init_fade_grid(GridPoint *grid, unsigned color)
{
#ifdef NONMATCHING
    int col, row;
#else
    /* the original turns a matrix that nothing reads */
    float matrix[4][4];
    int col, row;

    njUnitMatrix(MATRIX_ARG(matrix));
    njRotateZ(MATRIX_ARG(matrix), -EIGHTH_TURN);
#endif
    for (row = 0; row < (long)GRID_SIZE; ++row) {
        for (col = 0; col < (long)GRID_SIZE; ++col) {
            int index = row * GRID_SIZE + col;
            GridPoint *p = grid + index;
            p->x = col * (640.0F / GRID_CELLS);
            p->y = row * (480.0F / GRID_CELLS);
            p->u = col * (GRID_UV_MAX / GRID_CELLS);
            p->v = row * (GRID_UV_MAX / GRID_CELLS);
            p->color = color;
        }
    }
}

#pragma opt_unroll_loops reset
void darken_grid(GridPoint *grid, GridPathMotion *motion, float frame)
{
    int index = floorf(frame);
    /* @bug a frame of 30 or more reads keys[31], one past the path's last
     * key, and a fade's last ten samples are such frames */
    int next = index + 1;
    PositionKey *keys = motion->tracks->positions;
    float t = frame - index;
    float x = keys[index].position.x * (1 - t) + keys[next].position.x * t;
    float y = keys[index].position.y * (1 - t) + keys[next].position.y * t;
    paint_fade_grid(grid, x, -y, GRID_BRUSH_RADIUS, 0xff000000);
}

void lighten_grid(GridPoint *grid, GridPathMotion *motion, float frame)
{
    int index = floorf(frame);
    /* @bug the same read past the path's last key as darken_grid's */
    int next = index + 1;
    PositionKey *keys = motion->tracks->positions;
    float t = frame - index;
    float x = keys[index].position.x * (1 - t) + keys[next].position.x * t;
    float y = keys[index].position.y * (1 - t) + keys[next].position.y * t;
    paint_fade_grid(grid, x, -y, GRID_BRUSH_RADIUS, 0);
}

void draw_fade_grid(GridPoint *grid, TextureList *textures, int number,
                    float depth)
{
    int row, col;
    GridPoint *p;
    for (row = 0; row < (long)GRID_CELLS; ++row) {
        for (col = 0; col < (long)GRID_CELLS; ++col) {
            int index = row * GRID_SIZE + col;
            p = grid + index;
            draw_fade_tile(p, p + 1, p + (GRID_SIZE + 1), p + GRID_SIZE,
                           textures, number, depth);
        }
    }
}

void draw_fade_tile(GridPoint *a, GridPoint *b, GridPoint *c, GridPoint *d,
                    TextureList *textures, int number, float depth)
{
    SpriteVertex v[4];
    PolygonVertex p[4];

    /* every tile draws at GRID_Z, and depth is not read */
    (void)depth;
    if (textures) {
        v[0].x = a->x;
        v[0].y = a->y;
        v[0].z = GRID_Z;
        v[0].u = a->u / GRID_UV_MAX;
        v[0].v = a->v / GRID_UV_MAX;
        v[0].col = a->color;
        v[1].x = d->x;
        v[1].y = d->y;
        v[1].z = GRID_Z;
        v[1].u = d->u / GRID_UV_MAX;
        v[1].v = d->v / GRID_UV_MAX;
        v[1].col = d->color;
        v[2].x = b->x;
        v[2].y = b->y;
        v[2].z = GRID_Z;
        v[2].u = b->u / GRID_UV_MAX;
        v[2].v = b->v / GRID_UV_MAX;
        v[2].col = b->color;
        v[3].x = c->x;
        v[3].y = c->y;
        v[3].z = GRID_Z;
        v[3].u = c->u / GRID_UV_MAX;
        v[3].v = c->v / GRID_UV_MAX;
        v[3].col = c->color;
        njSetTexture(textures);
        njSetTextureNum(number);
        njDrawTexture(v, 4, njGetTextureNumG(), 1);
    } else {
        p[0].x = a->x;
        p[0].y = a->y;
        p[0].z = GRID_Z;
        p[0].col = a->color;
        p[1].x = d->x;
        p[1].y = d->y;
        p[1].z = GRID_Z;
        p[1].col = d->color;
        p[2].x = b->x;
        p[2].y = b->y;
        p[2].z = GRID_Z;
        p[2].col = b->color;
        p[3].x = c->x;
        p[3].y = c->y;
        p[3].z = GRID_Z;
        p[3].col = c->color;
        njDrawPolygon(p, 4, 1);
    }
}

#pragma opt_propagation off
void paint_fade_grid(GridPoint *grid, float x, float y, float radius,
                     unsigned color)
{
    int i;
    for (i = 0; i < GRID_POINTS; ++i, ++grid) {
        float dx = grid->x - x;
        float dy = grid->y - y;
        if (dx * dx + dy * dy < radius * radius) {
            grid->color = color;
        }
    }
}

#pragma opt_propagation reset
void increase_grid_alpha(GridPoint *grid)
{
    int i, alpha;
    for (i = 0; i < (long)GRID_POINTS; ++i) {
        GridPoint *p = &grid[i];
        alpha = p->channel.alpha;
        alpha += GRID_ALPHA_STEP;
        if (alpha >= GRID_ALPHA_OPAQUE) {
            alpha = GRID_ALPHA_OPAQUE;
        }
        p->channel.alpha = alpha;
    }
}

void decrease_grid_alpha(GridPoint *grid)
{
    int i, alpha;
    for (i = 0; i < (long)GRID_POINTS; ++i) {
        GridPoint *p = &grid[i];
        alpha = p->channel.alpha;
        alpha -= GRID_ALPHA_STEP;
        if (alpha < 0) {
            alpha = 0;
        }
        p->channel.alpha = alpha;
    }
}
