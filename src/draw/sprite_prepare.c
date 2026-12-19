#include "motion/angles.h"
#include "motion/math.h"
#include "ninja_memory.h"
#include "draw/sprite_quad.h"

void render_sprite(TextureList *textures, SpriteList *list, int index)
{
    SpriteQuad quad;
    prepare_sprite(&quad, list, index);
    njSetTexture(textures);
    draw_sprite_quad(&quad);
}

void prepare_sprite(SpriteQuad *out, SpriteList *list, int index)
{
    Sprite *sprite = &list->sprites[index];
    float distance;
    int angle;

    out->width = sprite->width;
    out->height = sprite->height;
    out->pivot_x = sprite->pivot_x;
    out->pivot_y = sprite->pivot_y;
    out->u0 = sprite->u0;
    out->v0 = sprite->v0;
    out->u1 = sprite->u1;
    out->v1 = sprite->v1;
    out->texture = sprite->texture;
    out->x = sprite->x * list->scale_x;
    out->y = sprite->y * list->scale_y;
    if (list->angle) {
        distance = game_sqrt(out->x * out->x + out->y * out->y);
        angle = game_angle(out->y, out->x);
        angle += list->angle;
        out->x = distance * njCos(angle);
        out->y = distance * njSin(angle);
    }
    out->x += list->x;
    out->y += list->y;
    out->angle = sprite->angle + list->angle;
    out->scale_x = list->scale_x;
    out->scale_y = list->scale_y;
#ifdef NONMATCHING
    for (unsigned i = 0; i < 4; ++i) {
        out->colors[i] = sprite->colors[i];
    }
#else
    njMemCopy(out->colors, sprite->colors, sizeof(out->colors));
#endif
    out->depth = list->depth + sprite->priority / SPRITE_PRIORITY_MAX;
    out->flags = sprite->flags;
}
