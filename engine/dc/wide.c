/* DC_ENGINE_SDK_TU hides the game's declarations of njDrawPolygon2D and
 * njDrawSprite2D, so this file can declare Ninja's own */
#define DC_ENGINE_SDK_TU
#include <sh4zam/shz_scalar.h>
#include "port.h"
#include "motion/mesh.h"

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag);
void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr);
void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr);

/* how far from an edge, in pixels, an x still counts as on it */
#define EDGE_TOLERANCE 1.0F
/* the most points port_polygon copies */
#define MOST_POINTS 16

enum { EDGE_LEFT = 1, EDGE_RIGHT = 2 };

int wide_draw;
float wide_anchor = WIDE_MIDDLE;
static float saved_view_tangent;
static int cone_widened;

void port_camera(Camera *camera)
{
    /* a picture can set its camera more than once. each call after the first
     * finds WIDE_X left by the one before */
    if (wide_draw) {
        njSetAspect(1, 1);
    }
    njSetCamera(camera);
    if (wide_draw) {
        njSetAspect(WIDE_X, 1);
    }
}

void port_cone(Camera *camera)
{
    setup_view_cone(camera);
    saved_view_tangent = view_tangent;
    cone_widened = 0;
    if (wide_draw) {
        view_tangent *= 1.0F / WIDE_X;
        cone_widened = 1;
    }
}

void port_restore_cone(void)
{
    if (cone_widened) {
        view_tangent = saved_view_tangent;
        cone_widened = 0;
    }
}

float port_screen_x(float x)
{
    return wide_draw ? shz_fmaf(x - wide_anchor, WIDE_X, wide_anchor) : x;
}

/* whether every x lies within EDGE_TOLERANCE of an edge, and both edges have
 * one. such a quad covers the screen's width, and left unsqueezed it
 * covers the 16:9 screen's too. a strip and a fan list the corners in
 * different orders, so each x is tested alone */
static int edge_to_edge(float a, float b, float c, float d)
{
    float xs[4] = {a, b, c, d};
    unsigned edges = 0;
    for (int i = 0; i < 4; i++) {
        if (xs[i] <= EDGE_TOLERANCE) {
            edges |= EDGE_LEFT;
        } else if (xs[i] >= WIDE_RIGHT - EDGE_TOLERANCE) {
            edges |= EDGE_RIGHT;
        } else {
            return 0;
        }
    }
    return edges == (EDGE_LEFT | EDGE_RIGHT);
}

/* only the calls in the sources tools/gcc.py's SCREEN lists reach port_quad
 * and port_polygon. every other njDrawTexture and njDrawPolygon2D draws
 * unsqueezed. src/task/trail_strip.c's must, since its vertices are projected
 * and so squeezed already */
void port_quad(SpriteVertex *vertices, int vertex_count, int texture, int flags)
{
    if (wide_draw && vertex_count == 4 &&
        !edge_to_edge(vertices[0].x, vertices[1].x, vertices[2].x,
                      vertices[3].x)) {
        NJS_TEXTURE_VTX copy[4];
        for (int i = 0; i < 4; i++) {
            copy[i] = vertices[i];
            copy[i].x = port_screen_x(vertices[i].x);
        }
        njDrawTexture(copy, vertex_count, texture, flags);
    } else {
        njDrawTexture(vertices, vertex_count, texture, flags);
    }
}

void port_polygon(Polygon2D *polygon, int vertex_count, float depth,
                  unsigned flags)
{
    NJS_POINT2 points[MOST_POINTS];
    NJS_COLOR colors[MOST_POINTS];
    NJS_COLOR uvs[MOST_POINTS];
    NJS_POINT2COL sdk;
    int count = vertex_count;
    int apply_wide;

    if (!polygon || !polygon->points || count <= 0 || count > MOST_POINTS) {
        return;
    }
    if (polygon->count > 0 && count > polygon->count) {
        count = polygon->count;
    }
    apply_wide = wide_draw &&
                 !(count == 4 &&
                   edge_to_edge(polygon->points[0].x, polygon->points[1].x,
                                polygon->points[2].x, polygon->points[3].x));
    for (int i = 0; i < count; i++) {
        points[i].x = apply_wide ? port_screen_x(polygon->points[i].x)
                                 : polygon->points[i].x;
        points[i].y = polygon->points[i].y;
        if (polygon->colors) {
            colors[i].color = (Uint32)polygon->colors[i];
        }
        if (polygon->uv) {
            uvs[i].tex.u = polygon->uv[i].u;
            uvs[i].tex.v = polygon->uv[i].v;
        }
    }
    sdk.p = points;
    sdk.col = polygon->colors ? colors : 0;
    sdk.tex = polygon->uv ? uvs : 0;
    sdk.num = (Uint32)count;
    njDrawPolygon2D(&sdk, count, depth, (Uint32)flags);
}

/* squeeze the sprite before Ninja turns it, so the sprite keeps its shape
 * only at angle 0. every caller's sprite has angle 0. draw_sprite_quad turns
 * its sprites itself and hands port_quad the turned corners */
void port_sprite(TextureSprite *sprite, int frame, float depth, unsigned flags)
{
    NJS_SPRITE sdk;
    NJS_TEXANIM anim;
    NJS_TEXLIST tlist;
    NJS_TEXNAME tname;

    if (!sprite) {
        return;
    }
    sdk.p.x = port_screen_x(sprite->x);
    sdk.p.y = sprite->y;
    sdk.p.z = sprite->z;
    sdk.sx = wide_draw ? sprite->sx * WIDE_X : sprite->sx;
    sdk.sy = sprite->sy;
    sdk.ang = (Angle)sprite->angle;
    sdk.tlist = 0;
    sdk.tanim = 0;
    if (sprite->frame && frame >= 0) {
        const TextureFrame *f = &sprite->frame[frame];
        anim.sx = f->width;
        anim.sy = f->height;
        anim.cx = f->cx;
        anim.cy = f->cy;
        anim.u1 = f->u1;
        anim.v1 = f->v1;
        anim.u2 = f->u2;
        anim.v2 = f->v2;
        anim.texid = f->texture;
        anim.attr = f->attr;
        sdk.tanim = &anim;
        if (sprite->list && sprite->list->textures && f->texture >= 0 &&
            (unsigned)f->texture < sprite->list->count) {
            const TextureName *src = &sprite->list->textures[f->texture];
            tname.filename = src->filename;
            tname.attr = (Uint32)src->attributes;
            tname.texaddr = (Uint32)src->address;
            tlist.textures = &tname;
            tlist.nbTexture = 1;
            anim.texid = 0;
            sdk.tlist = &tlist;
        }
    }
    njDrawSprite2D(&sdk, 0, depth, (Uint32)flags);
}
