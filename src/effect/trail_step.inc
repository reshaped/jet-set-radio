/* the includer defines TRAIL_TYPE, STEP_TRAIL and TRAIL_GROWTH, and
 * TRAIL_SCALE or TRAIL_VARIABLE_RATE. under TRAIL_VARIABLE_RATE, TRAIL_GROWTH
 * stands for TRAIL_SCALE too */
#include "timing.h"
int rand(void);
void aim_toward_vector(Angles *, Vec3 *, int);
void angles_to_vector(Angles *, Vec3 *);

/* CodeWarrior and the SH-4 port step byte offsets through vectors, the
 * includer's union over the fields from source to directions. where a pointer
 * is 4 bytes, source, timer and the four signed char counters fill vectors[0].
 * vectors[i] is then points[i - 1], and vectors[TRAIL_SAMPLES + i] is
 * directions[i - 1]. other builds index points and directions. the includer
 * may set TRAIL_SAMPLES, the length of both */
#if defined(__MWERKS__) || defined(__SH4__)
#ifndef TRAIL_SAMPLES
#define TRAIL_SAMPLES TRAIL_COUNT
#endif
#define TRACK_VALUE(type, field, offset)                                       \
    (*(type *)((char *)&trail->field + (offset)))
#define NEXT_POINT(axis) TRACK_VALUE(float, points[0].axis, dest)
#define PREV_POINT(axis) TRACK_VALUE(float, vectors[0].axis, source)
#define DIRECTION(axis) TRACK_VALUE(float, directions[0].axis, dest)
#define SHIFT_DIRECTION()                                                      \
    TRACK_VALUE(Vec3, directions[0], dest) =                                   \
        TRACK_VALUE(Vec3, vectors[TRAIL_SAMPLES], source)
#else
#define NEXT_POINT(axis) trail->points[i].axis
#define PREV_POINT(axis) trail->points[i - 1].axis
#define DIRECTION(axis) trail->directions[i].axis
#define SHIFT_DIRECTION() trail->directions[i] = trail->directions[i - 1]
#endif

/* the most a trail's direction turns toward its target in a step: 60 degrees,
 * rounded down */
enum { TRAIL_TURN_LIMIT = 0x2aaa };
/* sample 0 slows by TRAIL_SLOWING a second while its speed is over
 * TRAIL_SLOWEST */
#define TRAIL_SLOWEST 0.8F
#define TRAIL_SLOWING 1.4F

#pragma opt_common_subs off
#pragma opt_propagation off
/* advance the trail a step. each sample from last down to 1 takes the one
 * before it, moved along that one's direction. sample i moves by its direction
 * times speeds[i] * (TRAIL_SCALE + i * TRAIL_GROWTH). sample 0 starts again at
 * the source, aimed toward its target. trail->last must be below the sample
 * count: the step writes sample last */
void STEP_TRAIL(TRAIL_TYPE *trail)
{
#ifdef TRAIL_VARIABLE_RATE
    float step = TRAIL_GROWTH;
    float scale = step * trail->last + step;
    signed char i = trail->last;
#else
    signed char i = trail->last;
    float scale = i * TRAIL_GROWTH + TRAIL_SCALE;
#endif
    Vec3 delta;
#if defined(__MWERKS__) || defined(__SH4__)
    int source, dest;
#endif

    if (i >= 1) {
#if defined(__MWERKS__) || defined(__SH4__)
        source = ((i << 1) + (unsigned)i) * sizeof(float);
        dest = source;
#endif
        do {
            float speed;
            SHIFT_DIRECTION();
            trail->alphas[i] = trail->alphas[i - 1];
            trail->scales[i] = trail->scales[i - 1];
            trail->speeds[i] = trail->speeds[i - 1];
            trail->models[i] = trail->models[i - 1];
            speed = trail->speeds[i] * scale;
            NEXT_POINT(x) = PREV_POINT(x) + DIRECTION(x) * speed;
            NEXT_POINT(y) = PREV_POINT(y) + DIRECTION(y) * speed;
            NEXT_POINT(z) = PREV_POINT(z) + DIRECTION(z) * speed;
            scale -= TRAIL_GROWTH;
#if defined(__MWERKS__) || defined(__SH4__)
            source -= sizeof(Vec3);
            dest -= sizeof(Vec3);
#endif
            --i;
        } while (i >= 1);
    }
    if (trail->speeds[0] > TRAIL_SLOWEST) {
        trail->speeds[0] -= (float)TRAIL_SLOWING / GAME_TICKS_PER_SECOND;
    }

    delta.x = trail->source->target->x - trail->source->position->x;
    delta.y = trail->source->target->y - trail->source->position->y;
    delta.z = trail->source->target->z - trail->source->position->z;
    aim_toward_vector(&trail->angles, &delta, TRAIL_TURN_LIMIT);
    angles_to_vector(&trail->angles, trail->directions);
    trail->points[0] = *trail->source->position;
    trail->directions[0].x *= 3;
    trail->directions[0].y *= 3;
    trail->directions[0].z *= 3;
    trail->scales[0] = trail->alphas[0] = rand() / RAND_RANGE * 0.5F + 0.5F;
    trail->models[0] =
        rand() / RAND_RANGE < 0.5F ? TRAIL_FIRST_PAIR : TRAIL_SECOND_PAIR;
    trail->texture += 2;
    if (trail->texture >= TRAIL_TEXTURE_FRAMES) {
        trail->texture = 0;
    }
    if (++trail->tip_texture >= TRAIL_TEXTURE_FRAMES) {
        trail->tip_texture = 0;
    }
}
