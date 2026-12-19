/* CodeWarrior unrolls none of this file's loops */
#pragma opt_unroll_loops off
#include "draw/sprites.h"
#include "task/trail.h"
#include "task/queue.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#define DEFAULT_BLEND()                                                        \
    do {                                                                       \
        njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);    \
        njColorBlendingMode(NJD_DESTINATION_COLOR,                             \
                            NJD_COLOR_BLENDING_INVSRCALPHA);                   \
    } while (0)

/* positions[index], counted from offset bytes in. with offset at a pair,
 * index 0 and 1 are its points. -2 and -1 are those of the pair before */
#define ENDPOINT(strip, offset, index)                                         \
    (*(Vec3 *)((unsigned)(strip)->positions + (index) * sizeof(Vec3) +         \
               (offset)))

static inline void release_strip(Trail *trail)
{
    if (trail->strip) {
        detach_trail_strip(trail->strip);
        trail->strip = 0;
    }
}

#ifdef NONMATCHING
/* The tip already belongs to this picture. Each older pair is halfway
 * through the shift the final draw makes. Keep the growing strip's tail
 * anchored until it reaches capacity. */
static void draw_midpoint_strip(const Trail *trail)
{
    /* Skaters and vehicles both trail ten samples. */
    enum { PAIRS = 10 };
    TrailStrip strip = *trail->strip;
    if (!strip.count || strip.count > strip.capacity ||
        strip.capacity > PAIRS) {
        draw_trail_strip(trail->strip);
        return;
    }
    Vec3 positions[2 * PAIRS];
    positions[0] = trail->tip[0];
    positions[1] = trail->tip[1];
    unsigned n = 2 * strip.count;
    for (unsigned i = 2; i < n; ++i) {
        positions[i] =
            trail_halfway(strip.positions[i - 2], strip.positions[i]);
    }
    if (strip.count < strip.capacity) {
        positions[n] = strip.positions[n - 2];
        positions[n + 1] = strip.positions[n - 1];
        ++strip.count;
    }
    strip.positions = positions;
    draw_trail_strip(&strip);
}
#endif

void draw_trails(void)
{
    Trail *trail;
    TrailStrip *strip, *next;
    unsigned i;
#ifdef NONMATCHING
    /* the port also draws between ticks. only a tick's final draw adds a
     * pair or ages a detached strip. a clear that request_trail_clear asks
     * for also waits for that draw */
    int midpoint = port_is_midpoint();
    if (midpoint && clear_trails) {
        return;
    }
#else
    unsigned offset;
#endif

    if (clear_trails) {
        for (trail = trails; trail; trail = trail->next) {
            release_strip(trail);
        }
        for (strip = detached_strips; strip; strip = next) {
            next = strip->next;
            free_trail_strip(strip);
        }
        return;
    }

#ifdef NONMATCHING
    if (!midpoint && !queue_disabled) {
#else
    if (!queue_disabled) {
#endif
        for (trail = trails; trail; trail = trail->next) {
            if (trail->updated) {
                if (trail_clipped(trail->endpoints, trail->screen)) {
                    trail->direction.z = -1;
                } else {
                    trail->endpoints[0].z = 1.0F / trail->endpoints[0].z;
                    trail->endpoints[1].z = 1.0F / trail->endpoints[1].z;
                }
            } else {
                trail->direction.z = -1;
            }

            if (trail->direction.z >= 0) {
                if (!trail->strip) {
                    trail->strip =
                        create_trail_strip(trail->capacity, &trail->settings);
                }
                strip = trail->strip;
#ifdef NONMATCHING
                if (!strip || strip->capacity < 2) {
                    continue;
                }
                for (i = 2 * strip->capacity - 2; i > 0; i -= 2) {
                    strip->positions[i] = strip->positions[i - 2];
                    strip->positions[i + 1] = strip->positions[i - 1];
                }
#else
                i = 2 * strip->capacity - 2;
                if (i) {
                    /* i * sizeof(Vec3), the byte offset of positions[i] */
                    offset = (((int)i << 1) + i) << 2;
                    do {
                        ENDPOINT(strip, offset, 0) =
                            ENDPOINT(strip, offset, -2);
                        ENDPOINT(strip, offset, 1) =
                            ENDPOINT(strip, offset, -1);
                        offset -= 2 * sizeof(Vec3);
                        i -= 2;
                    } while (i);
                }
#endif
                strip->positions[0].x = trail->screen[0].x;
                strip->positions[0].y = trail->screen[0].y;
                strip->positions[0].z = trail->endpoints[0].z;
                strip->positions[1].x = trail->screen[1].x;
                strip->positions[1].y = trail->screen[1].y;
                strip->positions[1].z = trail->endpoints[1].z;
                if (strip->count < strip->capacity) {
                    ++strip->count;
                }
            } else {
                release_strip(trail);
            }
        }
        for (strip = detached_strips; strip; strip = next) {
            next = strip->next;
            if (strip->capacity <= 2) {
                free_trail_strip(strip);
            } else {
                --strip->capacity;
                if (strip->count > strip->capacity) {
                    strip->count = strip->capacity;
                }
                if (strip->uv) {
                    for (i = 0; i < strip->count; ++i) {
                        strip->uv[2 * i].x += strip->uv_step[0].x;
                        strip->uv[2 * i].y += strip->uv_step[0].y;
                        strip->uv[2 * i + 1].x += strip->uv_step[1].x;
                        strip->uv[2 * i + 1].y += strip->uv_step[1].y;
                    }
                }
                for (i = 0; i < strip->count; ++i) {
                    strip->colors[2 * i].alpha += strip->color_step[0].alpha;
                    strip->colors[2 * i].red += strip->color_step[0].red;
                    strip->colors[2 * i].green += strip->color_step[0].green;
                    strip->colors[2 * i].blue += strip->color_step[0].blue;
                    strip->colors[2 * i + 1].alpha +=
                        strip->color_step[1].alpha;
                    strip->colors[2 * i + 1].red += strip->color_step[1].red;
                    strip->colors[2 * i + 1].green +=
                        strip->color_step[1].green;
                    strip->colors[2 * i + 1].blue += strip->color_step[1].blue;
                }
            }
        }
    }

    for (trail = trails; trail; trail = trail->next) {
        DEFAULT_BLEND();
        if (trail->strip) {
#ifdef NONMATCHING
            if (midpoint && trail->tip_ready) {
                draw_midpoint_strip(trail);
                continue;
            }
#endif
            draw_trail_strip(trail->strip);
        }
    }
    for (strip = detached_strips; strip; strip = strip->next) {
        DEFAULT_BLEND();
        draw_trail_strip(strip);
    }
    DEFAULT_BLEND();
}
