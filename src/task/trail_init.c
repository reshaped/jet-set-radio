#pragma opt_propagation off
#pragma opt_unroll_loops off
#include "task/trail.h"

#define UV_STEP(side, field, intervals)                                        \
    strip->uv_step[side].field =                                               \
        (settings->end_uv[side].field - settings->start_uv[side].field) /      \
        (intervals)
#define COLOR_STEP(side, field, intervals)                                     \
    strip->color_step[side].field = (settings->end_color[side].field -         \
                                     settings->start_color[side].field) /      \
                                    (intervals)

#define SET_UV(side, field)                                                    \
    *(float *)((char *)&strip->uv[side].field + uv_offset) =                   \
        settings->start_uv[side].field + strip->uv_step[side].field * i
#define SET_COLOR(side, field)                                                 \
    *(float *)((char *)&strip->colors[side].field + color_offset) =            \
        settings->start_color[side].field + strip->color_step[side].field * i

TrailStrip *create_trail_strip(unsigned count, TrailSettings *settings)
{
    unsigned i, uv_offset;
    int last;
    TrailStrip *strip = syMalloc(sizeof(TrailStrip));

    strip->settings = *settings;
    /* count pairs of Vec3, count * 24 bytes */
    strip->positions = syMalloc((((int)count << 1) + count) << 3);
    if (settings->textures) {
        strip->uv = syMalloc(count * (2 * sizeof(TrailPoint)));
        last = -1;
        UV_STEP(0, x, count + last);
        UV_STEP(0, y, count - 1U);
        UV_STEP(1, x, count - 1U);
        UV_STEP(1, y, count - 1U);
    } else {
        strip->uv = 0;
    }

    strip->colors = syMalloc(count * (2 * sizeof(TrailColor)));
    last = -1;
    COLOR_STEP(0, alpha, count + last);
    COLOR_STEP(0, red, count - 1U);
    COLOR_STEP(0, green, count - 1U);
    COLOR_STEP(0, blue, count - 1U);
    COLOR_STEP(1, alpha, count - 1U);
    COLOR_STEP(1, red, count - 1U);
    COLOR_STEP(1, green, count - 1U);
    COLOR_STEP(1, blue, count - 1U);

    if (strip->uv) {
        i = 0;
        if (i < count) {
            uv_offset = 0;
            do {
                SET_UV(0, x);
                SET_UV(0, y);
                SET_UV(1, x);
                SET_UV(1, y);
                uv_offset += 2 * sizeof(TrailPoint);
            } while (++i < count);
        }
    }

    {
        unsigned color_offset;
        i = 0;
        if (i < count) {
            color_offset = 0;
            do {
                SET_COLOR(0, alpha);
                SET_COLOR(0, red);
                SET_COLOR(0, green);
                SET_COLOR(0, blue);
                SET_COLOR(1, alpha);
                SET_COLOR(1, red);
                SET_COLOR(1, green);
                SET_COLOR(1, blue);
                color_offset += 2 * sizeof(TrailColor);
            } while (++i < count);
        }
    }
    strip->capacity = count;
    strip->count = 0;
    strip->previous = 0;
    strip->next = 0;
    return strip;
}
