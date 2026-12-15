#ifndef JGR_GRID_PATH_H
#define JGR_GRID_PATH_H

#include "motion/vec3.h"

typedef struct {
    unsigned frame;
    Vec3 position;
} PositionKey;

typedef struct {
    PositionKey *positions;
    void *rotations;
    unsigned position_count, rotation_count;
} GridPathTrack;

typedef struct {
    GridPathTrack *tracks;
    unsigned frames;
    unsigned short channels, interpolation;
} GridPathMotion;

/* the brush's path. the grid fade reads only the position keys of its first
 * track */
extern GridPathMotion grid_path_motion;

#endif
