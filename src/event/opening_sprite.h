#ifndef JGR_OPENING_SPRITE_H
#define JGR_OPENING_SPRITE_H

#include "draw/texture_buffer.h"

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
#define OPENING_SPRITE_PRIORITY -5.0F

/* draw texture of textures over the whole screen */
static inline void draw_opening_sprite(TextureList *textures, int texture)
{
    TextureSprite sprite;
    TextureFrame frame;

    frame.width = SCREEN_WIDTH;
    frame.height = SCREEN_HEIGHT;
    frame.cx = 0;
    frame.cy = 0;
    frame.u1 = 0;
    frame.v1 = 0;
    frame.u2 = 160;
    frame.v2 = 120;
    frame.texture = texture;
    frame.attr = 0;
    sprite.list = textures;
    sprite.frame = &frame;
    sprite.angle = 0;
    sprite.sx = 1.0F;
    sprite.sy = 1.0F;
    sprite.x = 0.0F;
    sprite.y = 0.0F;
    njDrawSprite2D(&sprite, 0, OPENING_SPRITE_PRIORITY, 0);
}

#endif
