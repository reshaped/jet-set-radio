#include <assert.h>
#include <math.h>
#include <string.h>
#include "draw/sprite_quad.h"
#include "motion/vec3.h"

static TextureList textures;
static SpriteVertex strip[4];
static int draws, selected, rotations;

void njControl3D(unsigned flags)
{
    assert(!flags);
}
void njColorBlendingMode(int target, int mode)
{
    assert(mode == (target ? NJD_COLOR_BLENDING_INVSRCALPHA
                           : NJD_COLOR_BLENDING_SRCALPHA));
}
int njSetTexture(TextureList *t)
{
    assert(t == &textures);
    return 0;
}
int njSetTextureNum(unsigned id)
{
    selected = id;
    return 0;
}
unsigned njGetTextureNumG(void)
{
    return selected + 100;
}
void njDrawTexture(SpriteVertex *vertices, int count, int texture, int flags)
{
    assert(count == 4 && texture == selected + 100 && flags == 1);
    memcpy(strip, vertices, sizeof(strip));
    ++draws;
}
void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}
float game_sqrt(float v)
{
    return sqrtf(v);
}
int game_angle(float y, float x)
{
    assert(x == 6 && y == 0);
    return 0;
}
float njCos(int angle)
{
    assert(angle == 0x4000);
    return 0;
}
float njSin(int angle)
{
    assert(angle == 0x4000);
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    int i;
    memset(m, 0, 16 * sizeof(float));
    for (i = 0; i < 4; ++i) {
        m[i][i] = 1;
    }
}
void njRotateZ(float m[4][4], int angle)
{
    assert(angle == 0x4000 && m[0][0] == 1 && m[1][1] == 1);
    m[0][0] = m[1][1] = 0;
    m[1][0] = -1;
    m[0][1] = 1;
    ++rotations;
}
void njCalcPoint(float m[4][4], Vec3 *in, Vec3 *out)
{
    assert(in->z == 0);
    out->x = m[1][0] * in->y;
    out->y = m[0][1] * in->x;
    out->z = 0;
}

int main(void)
{
    Sprite sprites[2] = {{0}};
    SpriteList list = {0};
    Sprite *s = &sprites[1];
    int i, flip;
    list.count = 2;
    list.sprites = sprites;
    position_sprites(&list, 10, 20, 1);
    scale_sprites(&list, 2, 3);
    color_sprites(&list, 0xff112233);
    assert(sprites[0].colors[3] == 0xff112233 && s->colors[0] == 0xff112233);
    s->texture = 7;
    s->width = 8;
    s->height = 4;
    s->x = 3;
    s->pivot_x = s->pivot_y = 0.5F;
    s->priority = 32767;
    s->u1 = s->v1 = 1;
    for (i = 0; i < 4; ++i) {
        s->colors[i] = i;
    }
    /* bit 0 of flip sets SPRITE_FLIP_Y and bit 1 SPRITE_FLIP_X. a vertex
     * index keeps its row in bit 0 and its column in bit 1 */
    for (flip = 0; flip < 4; ++flip) {
        s->flags = flip << 3;
        draw_sprite(&textures, &list, 1);
        assert(selected == 7 && draws == flip + 1 && rotations == 0);
        for (i = 0; i < 4; ++i) {
            assert(strip[i].x == (i & 2 ? 32 : 16));
            assert(strip[i].y == (i & 1 ? 32 : 20));
            assert(strip[i].z == -0.5F && strip[i].col == (unsigned)i);
            assert(strip[i].u == ((i ^ flip) >> 1));
            assert(strip[i].v == ((i ^ flip) & 1));
        }
    }

    list.angle = 0x4000;
    color_sprite(&list, 1, 0xff000000);
    draw_sprite(&textures, &list, 1);
    assert(rotations == 4);
    for (i = 0; i < 4; ++i) {
        assert(strip[i].x == (i & 1 ? 12 : 24));
        assert(strip[i].y == (i & 2 ? 40 : 24));
        assert(strip[i].col == 0xff000000);
    }
    s->angle = -0x4000;
    draw_sprite(&textures, &list, 1);
    assert(rotations == 4 && strip[0].x == 10 && strip[0].y == 26);
    list.angle = s->angle = 0;
    draw_sprites(&textures, &list);
    assert(draws == 8 && selected == 7);
    return 0;
}
