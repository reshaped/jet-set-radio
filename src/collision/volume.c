#include "collision/volume.h"
#include "motion/motion.h"

#pragma opt_strength_reduction off
#pragma opt_propagation off
int in_volume(Vec3 *point, ConvexVolume *volume)
{
    unsigned i;
#ifndef NONMATCHING
    unsigned offset;
#endif
    Vec3 diff;
    Vec3 *face;
    i = 0;
    face = vec_at(volume->faces, i);
#ifndef NONMATCHING
    offset = i;
#endif
    do {
#ifdef NONMATCHING
        diff.x = face->x - point->x;
        diff.y = face->y - point->y;
        diff.z = face->z - point->z;
#else
        /* face's point, at a byte offset from faces[0] that steps with face */
        diff.x = *(float *)((char *)&volume->faces[0].x + offset) - point->x;
        diff.y = *(float *)((char *)&volume->faces[0].y + offset) - point->y;
        diff.z = *(float *)((char *)&volume->faces[0].z + offset) - point->z;
#endif
        if (vector_dot(&diff, face + VOLUME_FACES) < 0) {
            return 0;
        }
        ++i;
#ifndef NONMATCHING
        offset += sizeof(Vec3);
#endif
        ++face;
    } while (i < VOLUME_FACES);
    return 1;
}

int in_bounds(Vec3 *point, Bounds *bounds)
{
    if (point->x < bounds->min.x) {
        return 0;
    }
    if (point->x > bounds->max.x) {
        return 0;
    }
    if (point->y < bounds->min.y) {
        return 0;
    }
    if (point->y > bounds->max.y) {
        return 0;
    }
    if (point->z < bounds->min.z) {
        return 0;
    }
    if (point->z > bounds->max.z) {
        return 0;
    }
    return 1;
}
