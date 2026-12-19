#include <assert.h>
#include <dc/render.h>
#include <shine/pvr/packet.h>
#include "port.h"
#include "text/glyphs.h"
#include "text/text.h"

TextureList font_0 = {.count = 2}, font_1, font_2;
static ShinePvrVertex vertices[24];
static int used, pages, fallback, clamp = 1;
static Sprite panel[4];
static const Sprite *expected = glyphs;

void njControl3D(Uint32 flags)
{
    assert(!flags);
}

void njColorBlendingMode(int target, int mode)
{
    assert(mode == (target == NJD_SOURCE_COLOR
                        ? NJD_COLOR_BLENDING_SRCALPHA
                        : NJD_COLOR_BLENDING_INVSRCALPHA));
}

void njColorClampMode(int enabled)
{
    assert(enabled != clamp);
    clamp = enabled;
}

int njSetTexture(TextureList *textures)
{
    assert(textures == &font_0);
    return 1;
}

void *sprite_batch_begin(int index, int *shared, unsigned *count)
{
    assert(count && *count >= 1);
    assert(clamp == (expected == panel));
    assert(pages < 3 && index == expected[used / 4].texture);
    pages++;
    *shared = 1;
    return vertices + used;
}

void sprite_batch_end(void *next)
{
    used += expected == panel ? 16 : 8;
    assert(next == vertices + used);
}

void render_sprite(TextureList *textures, SpriteList *list, int index)
{
    assert(textures == &font_0 && list->sprites == expected &&
           index == fallback++);
}

static void check_panel(void)
{
    expected = panel;
    used = pages = 0;
    SpriteList list = {.sprites = panel,
                       .count = 4,
                       .scale_x = 1,
                       .scale_y = 1,
                       .depth = -0.2F};
    for (int i = 0; i < 4; ++i) {
        panel[i] = glyphs[0];
        panel[i].priority = i * 2;
        panel[i].flags |=
            (i & 1 ? SPRITE_FLIP_X : 0) | (i & 2 ? SPRITE_FLIP_Y : 0);
        for (int j = 0; j < 4; ++j) {
            panel[i].colors[j] = 0x80000000U + i * 4 + j;
        }
    }
    panel[0].x = 0;
    panel[0].width = 640;
    draw_sprites(&font_0, &list);
    assert(used == 16 && pages == 1 && !fallback);
    for (int i = 0; i < 16; ++i) {
        const Sprite *s = &panel[i / 4];
        const ShinePvrVertex *v = &vertices[i];
        float x = s->x + (i & 2 ? s->width : 0);
        assert(v->x == (i < 4 ? x : port_screen_x(x)));
        assert(v->z ==
               -1.0F / (list.depth + s->priority / SPRITE_PRIORITY_MAX));
        int right = (i & 2) != 0, bottom = (i & 1) != 0;
        assert(v->u == (right != !!(s->flags & SPRITE_FLIP_X) ? s->u1 : s->u0));
        assert(v->v ==
               (bottom != !!(s->flags & SPRITE_FLIP_Y) ? s->v1 : s->v0));
        assert(v->argb == s->colors[i % 4]);
    }
    expected = glyphs;
}

int main(void)
{
    const float depth = -0.175F;
    for (wide_draw = 0; wide_draw < 2; ++wide_draw) {
        used = pages = 0;
        wide_anchor = 322;
        draw_latin_text(196, 419, depth, "Hi\x81\x40\x82\x40$c[2]OK",
                        0x80ffffff, 1, 1);
        assert(pages == 3 && used == 24 && !fallback && clamp);
        for (int i = 0; i < 24; ++i) {
            const ShinePvrVertex *v = &vertices[i];
            const Sprite *g = &glyphs[i / 4];
            assert(v->flags == (i % 4 == 3 ? SHINE_PVR_EOL : SHINE_PVR_VERTEX));
            assert(v->x == port_screen_x(g->x + (i & 2 ? g->width : 0)));
            assert(v->y == g->y + (i & 1 ? g->height : 0));
            assert(v->z == -1.0F / (depth + g->priority / SPRITE_PRIORITY_MAX));
            assert(v->u == (i & 2 ? g->u1 : g->u0));
            assert(v->v == (i & 1 ? g->v1 : g->v0));
            assert(v->argb == (i < 16 ? 0x80ffffff : 0xffc80000));
        }
        check_panel();
    }
    /* A late unsupported sprite must leave the whole list to the fallback. */
    SpriteList list = {.sprites = glyphs,
                       .count = 6,
                       .scale_x = 1,
                       .scale_y = 1,
                       .depth = depth};
    glyphs[5].angle = 1;
    draw_sprites(&font_0, &list);
    assert(fallback == 6 && pages == 1);
    glyphs[5].angle = 0;
    list.scale_x = 2;
    fallback = 0;
    draw_sprites(&font_0, &list);
    assert(fallback == 6 && pages == 1);
    return 0;
}
