#include "draw/ninja_state.h"
#include "draw/sprites.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "port.h"
#endif

void draw_sprites(TextureList *textures, SpriteList *list)
{
    int count, i;
    njControl3D(0);
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
    count = list->count;
#if defined(DREAMCAST) && SHINE_SCENERY
    if (count > 1 && port_draw_sprite_batch(textures, list)) {
        return;
    }
#endif
    for (i = 0; i < count; ++i) {
        render_sprite(textures, list, i);
    }
}

void position_sprites(SpriteList *list, float x, float y, float depth)
{
    list->x = x;
    list->y = y;
    list->depth = depth;
}

void scale_sprites(SpriteList *list, float x, float y)
{
    list->scale_x = x;
    list->scale_y = y;
}

/* the original's loop colors one sprite a pass, so CodeWarrior mustn't unroll
 * it */
#pragma opt_unroll_loops off
void color_sprites(SpriteList *list, unsigned color)
{
    int count = list->count, i;
    for (i = 0; i < count; ++i) {
        Sprite *sprite = &list->sprites[i];
        sprite->colors[0] = color;
        sprite->colors[1] = color;
        sprite->colors[2] = color;
        sprite->colors[3] = color;
    }
}

void draw_sprite(TextureList *textures, SpriteList *list, int index)
{
    njControl3D(0);
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
    render_sprite(textures, list, index);
}

void color_sprite(SpriteList *list, int index, unsigned color)
{
    Sprite *sprite = &list->sprites[index];
    sprite->colors[0] = color;
    sprite->colors[1] = color;
    sprite->colors[2] = color;
    sprite->colors[3] = color;
}
