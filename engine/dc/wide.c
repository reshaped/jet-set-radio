/* DC_ENGINE_SDK_TU hides the game's declarations of njDrawPolygon2D and
 * njDrawSprite2D, so this file can declare Ninja's own */
#define DC_ENGINE_SDK_TU
#include <sh4zam/shz_scalar.h>
#include "port.h"
#include "motion/mesh.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include <stdbool.h>
#include <stdint.h>
#include <dc/render.h>
#include <shine/pvr/packet.h>
#include "draw/sprites.h"
#endif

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

#if defined(DREAMCAST) && SHINE_SCENERY
static inline void sprite_corner(ShinePvrVertex *v, unsigned control, float x,
                                 float y, float z, float u, float t,
                                 unsigned color)
{
    v->flags = control;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = u;
    v->v = t;
    v->argb = color;
    shine_pvr_commit(v);
}

static bool sprite_bounds_visible(const Sprite *sprite, float *out_l,
                                  float *out_t, float *out_r, float *out_b)
{
    /* Round at the pivot as draw_sprite_quad does. */
    float w = sprite->width * 0.5F, h = sprite->height * 0.5F;
    float cx = shz_opaquef(sprite->x + w), cy = shz_opaquef(sprite->y + h);
    float l = cx - w, r = cx + w, t = cy - h, b = cy + h;
    if (wide_draw &&
        !((l <= EDGE_TOLERANCE && r >= WIDE_RIGHT - EDGE_TOLERANCE) ||
          (r <= EDGE_TOLERANCE && l >= WIDE_RIGHT - EDGE_TOLERANCE))) {
        l = port_screen_x(l);
        r = port_screen_x(r);
    }
    float min_x = (l < r) ? l : r, max_x = (l < r) ? r : l;
    float min_y = (t < b) ? t : b, max_y = (t < b) ? b : t;
    /* Positive comparisons also reject NaN and offscreen sentinels (-2^31). */
    if (!(max_x > 0.0F && max_y > 0.0F && min_x < 640.0F && min_y < 576.0F)) {
        return false;
    }
    *out_l = l;
    *out_t = t;
    *out_r = r;
    *out_b = b;
    return true;
}

int port_draw_sprite_batch(TextureList *textures, const SpriteList *list)
{
    if (!textures || !list->sprites || list->count <= 0 || !list->depth ||
        list->angle || list->x || list->y || list->scale_x != 1 ||
        list->scale_y != 1) {
        return 0;
    }
    const Sprite *first = list->sprites, *end = first + list->count;
    for (const Sprite *sprite = first; sprite < end; ++sprite) {
        if ((unsigned)sprite->texture >= textures->count || sprite->angle ||
            sprite->pivot_x != 0.5F || sprite->pivot_y != 0.5F ||
            list->depth + sprite->priority / SPRITE_PRIORITY_MAX == 0) {
            return 0;
        }
    }
    njSetTexture(textures);
    const Sprite *sprite = first;
    int priority = first->priority;
    float z = -1.0F / (list->depth + priority / SPRITE_PRIORITY_MAX);
    while (sprite < end) {
        enum { RUN_CACHE = 32 };
        struct {
            const Sprite *sprite;
            float l, t, r, b;
        } cached[RUN_CACHE];
        float l, t, r, b;
        if (!sprite_bounds_visible(sprite, &l, &t, &r, &b)) {
            ++sprite;
            continue;
        }
        int page = sprite->texture, shared;
        uint32_t flat_col = sprite->colors[0];
        bool flat_run = (flat_col == (uint32_t)sprite->colors[1] &&
                         flat_col == (uint32_t)sprite->colors[2] &&
                         flat_col == (uint32_t)sprite->colors[3]);
        cached[0].sprite = sprite;
        cached[0].l = l;
        cached[0].t = t;
        cached[0].r = r;
        cached[0].b = b;
        unsigned span = 1, vis_count = 1;
        while (sprite + span < end && sprite[span].texture == page) {
            const Sprite *s = &sprite[span];
            if (flat_run && ((uint32_t)s->colors[0] != flat_col ||
                             (uint32_t)s->colors[1] != flat_col ||
                             (uint32_t)s->colors[2] != flat_col ||
                             (uint32_t)s->colors[3] != flat_col)) {
                break;
            }
            float sl, st, sr, sb;
            if (sprite_bounds_visible(s, &sl, &st, &sr, &sb)) {
                if (vis_count < RUN_CACHE) {
                    cached[vis_count].sprite = s;
                    cached[vis_count].l = sl;
                    cached[vis_count].t = st;
                    cached[vis_count].r = sr;
                    cached[vis_count].b = sb;
                }
                ++vis_count;
            }
            ++span;
        }
        const Sprite *run_end = sprite + span;
        if (flat_run) {
            unsigned emit_left = vis_count;
            void *sq = hw_sprites_begin(page, flat_col, &emit_left);
            if (!sq) {
                return 1;
            }
            if (emit_left > vis_count) {
                emit_left = vis_count;
            }
            if (emit_left == 0U) {
                hw_sprites_end(sq);
                return 1;
            }
            unsigned cached_n = vis_count < RUN_CACHE ? vis_count : RUN_CACHE;
            unsigned ci = 0;
            while (emit_left > 0U && ci < cached_n) {
                const Sprite *s = cached[ci].sprite;
                if (priority != s->priority) {
                    priority = s->priority;
                    z = -1.0F / (list->depth + priority / SPRITE_PRIORITY_MAX);
                }
                float u0 = s->u0, u1 = s->u1, v0 = s->v0, v1 = s->v1;
                if (s->flags & SPRITE_FLIP_X) {
                    u0 = s->u1;
                    u1 = s->u0;
                }
                if (s->flags & SPRITE_FLIP_Y) {
                    v0 = s->v1;
                    v1 = s->v0;
                }
                sq =
                    hw_sprite_emit(sq, cached[ci].l, cached[ci].t, cached[ci].r,
                                   cached[ci].b, z, u0, v0, u1, v1);
                ++ci;
                --emit_left;
            }
            sprite = cached[ci - 1U].sprite + 1;
            while (emit_left > 0U && sprite < run_end) {
                if (sprite_bounds_visible(sprite, &l, &t, &r, &b)) {
                    if (priority != sprite->priority) {
                        priority = sprite->priority;
                        z = -1.0F /
                            (list->depth + priority / SPRITE_PRIORITY_MAX);
                    }
                    float u0 = sprite->u0, u1 = sprite->u1, v0 = sprite->v0,
                          v1 = sprite->v1;
                    if (sprite->flags & SPRITE_FLIP_X) {
                        u0 = sprite->u1;
                        u1 = sprite->u0;
                    }
                    if (sprite->flags & SPRITE_FLIP_Y) {
                        v0 = sprite->v1;
                        v1 = sprite->v0;
                    }
                    sq = hw_sprite_emit(sq, l, t, r, b, z, u0, v0, u1, v1);
                    --emit_left;
                }
                ++sprite;
            }
            hw_sprites_end(sq);
            continue;
        }
        unsigned req_vis = vis_count;
        ShinePvrVertex *out = sprite_batch_begin(page, &shared, &req_vis);
        if (!out) {
            return 1;
        }
        unsigned emit_left = shared ? req_vis : 1U;
        if (emit_left > vis_count) {
            emit_left = vis_count;
        }
        if (emit_left == 0U) {
            sprite_batch_end(out);
            return 1;
        }
        unsigned cached_n = vis_count < RUN_CACHE ? vis_count : RUN_CACHE;
        unsigned ci = 0;
        while (emit_left > 0U && ci < cached_n) {
            const Sprite *s = cached[ci].sprite;
            if (priority != s->priority) {
                priority = s->priority;
                z = -1.0F / (list->depth + priority / SPRITE_PRIORITY_MAX);
            }
            float u0 = s->u0, u1 = s->u1, v0 = s->v0, v1 = s->v1;
            if (s->flags & SPRITE_FLIP_X) {
                u0 = s->u1;
                u1 = s->u0;
            }
            if (s->flags & SPRITE_FLIP_Y) {
                v0 = s->v1;
                v1 = s->v0;
            }
            sprite_corner(out++, SHINE_PVR_VERTEX, cached[ci].l, cached[ci].t,
                          z, u0, v0, s->colors[0]);
            sprite_corner(out++, SHINE_PVR_VERTEX, cached[ci].l, cached[ci].b,
                          z, u0, v1, s->colors[1]);
            sprite_corner(out++, SHINE_PVR_VERTEX, cached[ci].r, cached[ci].t,
                          z, u1, v0, s->colors[2]);
            sprite_corner(out++, SHINE_PVR_EOL, cached[ci].r, cached[ci].b, z,
                          u1, v1, s->colors[3]);
            ++ci;
            --emit_left;
        }
        sprite = cached[ci - 1U].sprite + 1;
        while (emit_left > 0U && sprite < run_end) {
            if (sprite_bounds_visible(sprite, &l, &t, &r, &b)) {
                if (priority != sprite->priority) {
                    priority = sprite->priority;
                    z = -1.0F / (list->depth + priority / SPRITE_PRIORITY_MAX);
                }
                float u0 = sprite->u0, u1 = sprite->u1, v0 = sprite->v0,
                      v1 = sprite->v1;
                if (sprite->flags & SPRITE_FLIP_X) {
                    u0 = sprite->u1;
                    u1 = sprite->u0;
                }
                if (sprite->flags & SPRITE_FLIP_Y) {
                    v0 = sprite->v1;
                    v1 = sprite->v0;
                }
                sprite_corner(out++, SHINE_PVR_VERTEX, l, t, z, u0, v0,
                              sprite->colors[0]);
                sprite_corner(out++, SHINE_PVR_VERTEX, l, b, z, u0, v1,
                              sprite->colors[1]);
                sprite_corner(out++, SHINE_PVR_VERTEX, r, t, z, u1, v0,
                              sprite->colors[2]);
                sprite_corner(out++, SHINE_PVR_EOL, r, b, z, u1, v1,
                              sprite->colors[3]);
                --emit_left;
            }
            ++sprite;
        }
        sprite_batch_end(out);
    }
    return 1;
}
#endif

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

    if (!polygon || !polygon->points || count <= 0) {
        return;
    }
    if (polygon->count > 0 && count > polygon->count) {
        count = polygon->count;
    }
    if (count > MOST_POINTS) {
        return;
    }
    apply_wide = wide_draw &&
                 !(count == 4 &&
                   edge_to_edge(polygon->points[0].x, polygon->points[1].x,
                                polygon->points[2].x, polygon->points[3].x));
    int copy_uv = polygon->uv != 0 && (flags & NJD_USE_TEXTURE) != 0;
    for (int i = 0; i < count; i++) {
        points[i].x = apply_wide ? port_screen_x(polygon->points[i].x)
                                 : polygon->points[i].x;
        points[i].y = polygon->points[i].y;
        if (polygon->colors) {
            colors[i].color = (Uint32)polygon->colors[i];
        }
        if (copy_uv) {
            uvs[i].tex.u = polygon->uv[i].u;
            uvs[i].tex.v = polygon->uv[i].v;
        }
    }
    sdk.p = points;
    sdk.col = polygon->colors ? colors : 0;
    sdk.tex = copy_uv ? uvs : 0;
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
