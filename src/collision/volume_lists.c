#include "collision/volume.h"

/* volume i's byte offset in a list, i times a ConvexVolume's 144 bytes.
 * VOLUME_OFFSET spells it (8 * i + i) * 16 */
#define VOLUME_OFFSET(i) ((((i) << 3) + (unsigned)(i)) * 16)

#pragma opt_propagation off
int in_step_volumes(Vec3 *point, TriggerStep *step)
{
    unsigned i, offset;
    if (!point || !step) {
        return 0;
    }
    i = 0;
    offset = VOLUME_OFFSET(i);
    while (i < step->volume_count) {
        if (in_volume(point,
                      (ConvexVolume *)((char *)step->volumes + offset))) {
            return 1;
        }
        ++i;
        offset += sizeof(ConvexVolume);
    }
    return 0;
}

int in_fail_volumes(Vec3 *point, TriggerStep *step)
{
    unsigned i, offset;
    if (!point || !step) {
        return 0;
    }
    i = 0;
    offset = VOLUME_OFFSET(i);
    while (i < step->fail_volume_count) {
        if (in_volume(point,
                      (ConvexVolume *)((char *)step->fail_volumes + offset))) {
            return 1;
        }
        ++i;
        offset += sizeof(ConvexVolume);
    }
    return 0;
}
