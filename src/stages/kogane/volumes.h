#ifndef JGR_STAGE2_VOLUMES_H
#define JGR_STAGE2_VOLUMES_H

#include "collision/respawn.h"

/* each list of respawn volumes ends with a null. update_stage2_volumes
 * registers each volume of stage2_volumes_n with stage2_respawn_n. a
 * skater inside one of them gets that respawn */
extern ConvexVolume *stage2_volumes_0[], *stage2_volumes_1[],
    *stage2_volumes_2[];
extern PlayerRespawn stage2_respawn_0, stage2_respawn_1, stage2_respawn_2;

#endif
