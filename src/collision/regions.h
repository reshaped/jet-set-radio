#ifndef JGR_COLLISION_REGIONS_H
#define JGR_COLLISION_REGIONS_H

#include "collision/volume.h"

enum { REGION_FIXED_TARGET = 1 };

/* a camera for a skater inside bounds. the view sits at position, and aims
 * at target where target_mode is REGION_FIXED_TARGET, or else at the skater.
 * fov and roll are in 1/65536 turns. with interpolate_fov set, the field of
 * view comes from fov_keys by the skater's horizontal distance from position.
 * a skater nearer than the first key's position gets that key's fov. one
 * farther than the second key's gets that key's, and one between a blend */
typedef struct {
    unsigned target_mode;
    ConvexVolume bounds;
    Vec3 position, target;
    int fov, roll;
    unsigned interpolate_fov;
    struct {
        Vec3 position;
        int fov;
    } fov_keys[2];
} TriggerRegion;

typedef struct {
    TriggerRegion *regions;
    unsigned count;
} RegionList;

enum { REGION_LIMIT = 10 };

/* reset_regions empties both queues. register_regions queues a list, and
 * query_region queues position with result, setting *result to null.
 * check_regions sets each *result to the last region holding its position,
 * taking the lists in the order queued. each queue takes REGION_LIMIT entries
 * between resets. the original never returns for one more, and the port drops
 * it. query_region ignores a null position or result, and the port's
 * register_regions a null list */
void reset_regions(void);
void check_regions(void);
void query_region(Vec3 *position, TriggerRegion **result);
void register_regions(RegionList *list);

#endif
