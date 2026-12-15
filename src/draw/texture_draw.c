#include "draw/texture_buffer.h"

void draw_texture_buffer(TextureList *list, unsigned index, float x, float y,
                         float priority, unsigned flags)
{
    TextureFrame frame;
    TextureSprite sprite;
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;

    frame.width = TEXINFO_WIDTH(info);
    frame.height = TEXINFO_HEIGHT(info);
    sprite.list = list;
    frame.cx = 0;
    sprite.frame = &frame;
    frame.cy = 0;
    sprite.angle = 0;
    frame.u1 = 0;
    frame.v1 = 0;
    sprite.sx = 1;
    sprite.sy = 1;
    frame.u2 = FRAME_UV_SIDE;
    frame.v2 = FRAME_UV_SIDE;
    sprite.x = x;
    sprite.y = y;
    frame.texture = index;
    frame.attr = 0;
    /* sprite.z stays unset, since njDrawSprite2D takes its depth from
     * priority. the shifts drop bit 0 of flags, NJD_SPRITE_ANGLE */
    njDrawSprite2D(&sprite, 0, priority, (flags >> 1) << 1);
}
