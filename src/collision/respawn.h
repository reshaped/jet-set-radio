#ifndef JGR_RESPAWN_H
#define JGR_RESPAWN_H

#include "collision/volume.h"
#include "motion/motion.h"

typedef struct {
    Vec3 velocity, position;
    Angles rotation;
} PlayerRespawn;

enum { MAX_RESPAWN_VOLUMES = 10, MAX_PLAYER_PROBES = 5 };

/* reset_respawn_volumes empties both queues. check_respawn_volumes tests
 * each probe with the volumes in the order queued. the first volume that
 * holds a probe points the probe's *result at a copy of the volume's
 * parameters. it also points the volume's *contact at a copy of the probe's
 * point. the copies last until the next check */
void reset_respawn_volumes(void);
void check_respawn_volumes(void);
/* register_respawn_volume queues a copy of volume and of parameters, and
 * clears *contact. contact may be null, and must last until the check.
 * register_player_probe queues a copy of point and clears *result alike.
 * MAX_RESPAWN_VOLUMES volumes and MAX_PLAYER_PROBES probes fit between
 * resets. the original writes beyond its arrays for more, and the port drops
 * them */
void register_respawn_volume(ConvexVolume *volume, PlayerRespawn *parameters,
                             Vec3 **contact);
void register_player_probe(Vec3 *point, PlayerRespawn **result);

#endif
