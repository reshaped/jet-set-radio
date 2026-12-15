#include "draw/sprites.h"
#include "task/trail.h"
#include "draw/sprite_quad.h"
#include "draw/render.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

/* where draw_trail_strip builds a strip's vertices for the draw call. it is
 * save_buffer's linked address, which the shadows use as scratch too */
#define STRIP_VERTICES 0x8cfc0000

void free_trail_strip(TrailStrip *strip)
{
    REMOVE_TRAIL(detached_strips, strip);
    if (strip->positions) {
        syFree(strip->positions);
    }
    if (strip->uv) {
        syFree(strip->uv);
    }
    if (strip->colors) {
        syFree(strip->colors);
    }
    syFree(strip);
}

void detach_trail_strip(TrailStrip *strip)
{
    PREPEND_TRAIL(detached_strips, strip);
}

#define COMPONENT(value)                                                       \
    ((value) < 0 ? 0 : (value) > 1 ? 255 : (unsigned)((value) * 255.0F))

static unsigned pack_trail_color(TrailColor *color)
{
    unsigned alpha = COMPONENT(color->alpha);
    unsigned red = COMPONENT(color->red);
    unsigned green = COMPONENT(color->green);
    unsigned blue = COMPONENT(color->blue);
    return (alpha << 24) | (red << 16) | (green << 8) | blue;
}

void draw_trail_strip(TrailStrip *strip)
{
    unsigned i;
    if (strip->count > 1) {
        if (strip->settings.blend) {
            njColorBlendingMode(0, strip->settings.source);
            njColorBlendingMode(1, strip->settings.destination);
        }
        if (strip->settings.textures) {
            SpriteVertex *vertices;
            int id, index;
            njSetTexture(strip->settings.textures);
            index = strip->settings.texture;
#ifdef NONMATCHING
            if (!strip->settings.textures->textures || index < 0 ||
                (unsigned)index >= strip->settings.textures->count ||
                !strip->settings.textures->textures[index].address) {
                return;
            }
            id = *(int *)(uintptr_t)strip->settings.textures->textures[index]
                      .address;
#else
            /* the word at textures[index].address, with the entry found as a
             * byte offset. a TextureName is 12 bytes */
            id = *(int *)*(unsigned *)((char *)&strip->settings.textures
                                           ->textures->address +
                                       (((index << 1) + (unsigned)index) << 2));
#endif
            vertices = (SpriteVertex *)STRIP_VERTICES;
            for (i = 0; i < 2 * strip->count; ++i) {
                vertices[i].x = strip->positions[i].x;
                vertices[i].y = strip->positions[i].y;
                vertices[i].z = strip->positions[i].z;
                vertices[i].u = strip->uv[i].x;
                vertices[i].v = strip->uv[i].y;
                vertices[i].col = pack_trail_color(&strip->colors[i]);
            }
            njDrawTexture(vertices, 2 * strip->count, id, 1);
        } else {
            PolygonVertex *vertices = (PolygonVertex *)STRIP_VERTICES;
            for (i = 0; i < 2 * strip->count; ++i) {
                vertices[i].x = strip->positions[i].x;
                vertices[i].y = strip->positions[i].y;
                vertices[i].z = strip->positions[i].z;
                vertices[i].col = pack_trail_color(&strip->colors[i]);
            }
            njDrawPolygon(vertices, 2 * strip->count, 1);
        }
    }
}
