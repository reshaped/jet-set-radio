#ifndef JGR_TRAIL_SEGMENTS_H
#define JGR_TRAIL_SEGMENTS_H

#include "motion/vec3.h"
#include "draw/material.h"

/* TRAIL_COUNT is the samples of a Trail or a ScriptTrail. the rest are bits
 * of a trail's flags. TRAIL_FINISHED marks a trail that is done, which
 * DRAW_TRAIL skips. TRAIL_RETRACTING marks one that shortens from both ends.
 * TRAIL_HIT marks one cut short by a hit on a sample's body. TRAIL_BLOCKED
 * marks one cut short by a hit on its segment */
enum {
    TRAIL_COUNT = 30,
    TRAIL_FINISHED = 2,
    TRAIL_RETRACTING = 4,
    TRAIL_BLOCKED = 8,
    TRAIL_HIT = 16
};

/* a trail's segments and tip take textures 0 to TRAIL_TEXTURE_FRAMES - 1 of
 * its list in turn */
enum { TRAIL_TEXTURE_FRAMES = 8 };

/* a sample's models entry: where its pair of segment models starts in the
 * draw's TRAIL_MODELS */
enum { TRAIL_FIRST_PAIR = 0, TRAIL_SECOND_PAIR = 2 };

/* position is where a trail's new samples start, and target the point they
 * aim toward. a trail grows for duration ticks, then retracts */
typedef struct {
    Vec3 *position, *target;
    unsigned duration;
} TrailSource;

#endif
