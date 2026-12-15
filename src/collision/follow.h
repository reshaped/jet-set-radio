#ifndef JGR_FOLLOW_H
#define JGR_FOLLOW_H

#include "collision/volume.h"

typedef struct {
    ConvexVolume bounds;
    Vec3 center;
} FollowShape;

/* a volume placed under the current matrix by create_follow_volume and each
 * update_follow_volume. bounds and center are shape's, placed. position is
 * center as of the last placing, and previous as of the one before. axes and
 * previous_axes are the matrix's at those placings */
typedef struct FollowVolume {
    FollowShape shape;
    ConvexVolume bounds;
    Vec3 center, position, previous;
    Vec3 axes[3], previous_axes[3];
} FollowVolume;

/* what a probe learns of the volume it lies in. velocity is how far the
 * volume's point at the probe moved between the last two placings. position
 * is the volume's center, and offset the center's move */
typedef struct {
    Vec3 velocity, position, offset;
} PlayerFollow;

enum { MAX_FOLLOW_VOLUMES = 50, MAX_FOLLOW_PROBES = 10 };

/* the probes and volumes registered since the last reset. their pointers must
 * stay valid through the next check_follow_volumes */
extern Vec3 *follow_probes[MAX_FOLLOW_PROBES];
extern PlayerFollow **follow_results[MAX_FOLLOW_PROBES];
extern unsigned follow_probe_count;
extern FollowVolume *follow_volumes[MAX_FOLLOW_VOLUMES];
extern int *follow_flags[MAX_FOLLOW_VOLUMES];
extern unsigned follow_volume_count;

/* register_follow_probe registers point and result. result may be null, and
 * otherwise *result becomes null. the original registers a null point too,
 * and the port drops it. MAX_FOLLOW_PROBES probes and MAX_FOLLOW_VOLUMES
 * volumes fit between resets. the original writes past the arrays for more, and
 * the port drops them */
void register_follow_probe(Vec3 *point, PlayerFollow **result);
void reset_follow_volumes(void);
/* each volume takes the first registered probe inside it, and no other. that
 * probe's non-null result gets a PlayerFollow for the volume. a probe in two
 * volumes keeps the later one's. the volume's non-null contact flag gets
 * 1. a result or flag that no volume reaches keeps its registered 0. each
 * check holds MAX_FOLLOW_PROBES PlayerFollows, which last until the next. the
 * original writes past them for more, and the port leaves later results 0 */
void check_follow_volumes(void);
/* create_follow_volume copies shape and places it, with no move yet.
 * update_follow_volume places it again and registers it, with *contact set to
 * 0 for the next check. contact may be null. the port's create_follow_volume
 * returns null when memory runs out */
FollowVolume *create_follow_volume(const FollowShape *shape);
void free_follow_volume(FollowVolume *volume);
void update_follow_volume(FollowVolume *volume, int *contact);
void transform_follow_bounds(ConvexVolume *destination, ConvexVolume *source);
/* *velocity gets point less the spot at point's place in volume as of the
 * placing before. the original never returns for axes whose determinant is 0.
 * the port gives zero for those and for nearly singular ones */
void compute_follow_velocity(Vec3 *velocity, Vec3 *point, FollowVolume *volume);

#endif
