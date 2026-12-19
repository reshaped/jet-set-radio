#ifndef JGR_TRAIL_H
#define JGR_TRAIL_H

#include "task/pool.h"
#include "draw/sprite_quad.h"
#include "textures/texture.h"

typedef struct {
    float x, y;
} TrailPoint;

typedef struct {
    float alpha, red, green, blue;
} TrailColor;

/* how a strip draws. index 0 or 1 of a color or UV is a pair's first or
 * second point. the front pair takes the start values. each pair after it
 * takes a step more toward the end values, which the last pair reaches.
 * blend has the strip drawn with source and destination as its blending
 * modes */
typedef struct {
    TextureList *textures; /* or null for no texture */
    int texture;
    TrailColor start_color[2], end_color[2];
    TrailPoint start_uv[2], end_uv[2];
    int blend, source, destination;
} TrailSettings;

/* a ribbon of pairs of points. positions holds each pair's two points one
 * after the other, the newest pair first. a point is x and y on the screen,
 * and 1/z. uv and colors follow the same order. count is the pairs filled,
 * up to capacity */
typedef struct TrailStrip TrailStrip;
struct TrailStrip {
    TrailSettings settings;
    Vec3 *positions;
    TrailPoint *uv;
    TrailColor *colors;
    unsigned capacity, count;
    TrailPoint uv_step[2];
    TrailColor color_step[2];
    TrailStrip *previous, *next;
};

typedef struct Trail Trail;
struct Trail {
    int updated;
    Vec3 endpoints[2];
    SpritePoint screen[2];
    Vec3 direction;
    TrailSettings settings;
    TrailStrip *strip;
    unsigned capacity;
    int lifetime;
    Trail *previous, *next;
#ifdef NONMATCHING
    /* The last tick's input pair and this midpoint's projected tip. */
    Vec3 previous_points[2], tip[2];
    int tip_ready;
#endif
};

#ifdef NONMATCHING
static inline Vec3 trail_halfway(Vec3 a, Vec3 b)
{
    return (Vec3){(a.x + b.x) * .5F, (a.y + b.y) * .5F, (a.z + b.z) * .5F};
}
#endif

/* trails lists the live trails, and retired_trails those retired.
 * detached_strips lists the strips that trails let go of. each draw_trails
 * drops a detached strip's last pair. the rest move a step toward the end
 * colors and UVs. a strip down to 2 pairs is freed instead */
extern Trail *trails, *retired_trails;
extern TrailStrip *detached_strips;
extern int clear_trails;

/* a live trail, whose strips hold count pairs, at least 2. settings is
 * copied */
Trail *create_motion_trail(unsigned count, TrailSettings *settings);
/* give trail its pair for this tick: points, under the current matrix.
 * direction, if not null, goes under the matrix too. the next draw_trails
 * puts an updated pair in view at the front of the trail's strip. it starts
 * a strip for a trail that has none. a trail that missed its update lets
 * its strip go to detached_strips. so does one with a point out of view, or
 * with a direction whose z is negative */
void update_motion_trail(Trail *trail, Vec3 *points, Vec3 *direction);
/* take trail off the live list, which stops its drawing, and keep its
 * strip. begin_trail_frame frees it 3 seconds later. until then a call of
 * update_motion_trail on it is harmless */
void retire_motion_trail(Trail *trail);
/* a strip of count pairs, at least 2, none filled, with its colors and UVs
 * set from settings */
TrailStrip *create_trail_strip(unsigned count, TrailSettings *settings);
/* take strip off detached_strips and free it. strip must be on that list */
void free_trail_strip(TrailStrip *strip);
void detach_trail_strip(TrailStrip *strip);
void draw_trail_strip(TrailStrip *strip);
/* 1 if either point of a pair is out of view, else 0. a point is in view
 * at a z over 1 and under 500, on the 640-by-480 screen */
int trail_clipped(Vec3 *points, SpritePoint *screen);

#define PREPEND_TRAIL(head, item)                                              \
    do {                                                                       \
        if (head)                                                              \
            (head)->previous = (item);                                         \
        (item)->next = (head);                                                 \
        (item)->previous = 0;                                                  \
        (head) = (item);                                                       \
    } while (0)

#ifdef NONMATCHING
#define REMOVE_TRAIL(head, item)                                               \
    do {                                                                       \
        __typeof__(item) trail_rm_item = (item);                               \
        if (trail_rm_item->previous) {                                         \
            trail_rm_item->previous->next = trail_rm_item->next;               \
            if (trail_rm_item->next)                                           \
                trail_rm_item->next->previous = trail_rm_item->previous;       \
        } else {                                                               \
            (head) = trail_rm_item->next;                                      \
            if (trail_rm_item->next)                                           \
                trail_rm_item->next->previous = 0;                             \
        }                                                                      \
    } while (0)
#else
#define REMOVE_TRAIL(head, item)                                               \
    do {                                                                       \
        if ((item)->previous) {                                                \
            (item)->previous->next = (item)->next;                             \
            if ((item)->next)                                                  \
                (item)->next->previous = (item)->previous;                     \
        } else {                                                               \
            (head) = (item)->next;                                             \
            if ((item)->next)                                                  \
                (item)->next->previous = 0;                                    \
        }                                                                      \
    } while (0)
#endif

/* init_trail_queue empties the three lists, freeing nothing.
 * begin_trail_frame starts a tick. it marks every live trail as missing its
 * update, and cancels a clear. it counts each retired trail down, and frees
 * those whose time is up. draw_trails adds the tick's pairs and ages the
 * detached strips, unless queue_disabled is set. then it draws the live
 * trails' strips and the detached ones. request_trail_clear has the next
 * draw_trails free those strips and draw nothing */
void init_trail_queue(void);
void begin_trail_frame(void);
void draw_trails(void);
void free_retired_trails(void);
void request_trail_clear(void);

#endif
