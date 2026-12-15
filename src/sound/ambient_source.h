#ifndef JGR_SOUND_AMBIENT_SOURCE_H
#define JGR_SOUND_AMBIENT_SOURCE_H

#include "motion/vec3.h"

typedef struct {
    int bank, sound;
    Vec3 position;
    /* the square of the camera distance within which the source plays */
    float distance_squared;
} AmbientSource;

enum { AMBIENT_SOURCE_COUNT = 4 };

/* update_ambient_sound keeps source i's effect in its stage group's
 * effects[i] */
extern AmbientSource ambient_sources[AMBIENT_SOURCE_COUNT];

#endif
