#include "motion/vec3.h"
#include "player/player_contact_motion.h"

#pragma aligndata8(player_hit_order)
int player_hit_order[PLAYER_HIT_PRIORITIES] = {
    /* another skater's parts, head and trunk first */
    BODY_HEAD,
    BODY_NECK,
    BODY_CHEST,
    BODY_WAIST,
    BODY_PELVIS,
    BODY_ROOT,
    BODY_LEFT_CLAVICLE,
    BODY_RIGHT_CLAVICLE,
    BODY_LEFT_HIP,
    BODY_RIGHT_HIP,
    BODY_LEFT_HAND,
    BODY_RIGHT_HAND,
    BODY_LEFT_ELBOW,
    BODY_RIGHT_ELBOW,
    BODY_LEFT_SHOULDER,
    BODY_RIGHT_SHOULDER,
    BODY_LEFT_SKATE,
    BODY_RIGHT_SKATE,
    BODY_LEFT_KNEE,
    BODY_RIGHT_KNEE,
    /* every other kind of body, after any skater's */
    BODY_OBSTACLE,
    BODY_VEHICLE,
    BODY_VEHICLE_ALT,
    BODY_HEAVY,
    BODY_BLAST,
    BODY_TRAIL,
    BODY_KNOCKDOWN,
    BODY_GUARD_ALT,
    BODY_ENEMY,
    BODY_HIT_SEQUENCE,
    BODY_TRIO,
};

int player_hit_groups[PLAYER_BODY_PARTS] = {
    IMPACT_LEFT,   IMPACT_LEFT,   IMPACT_LEFT,   IMPACT_CENTER, IMPACT_RIGHT,
    IMPACT_RIGHT,  IMPACT_RIGHT,  IMPACT_CENTER, IMPACT_CENTER, IMPACT_CENTER,
    IMPACT_CENTER, IMPACT_CENTER, IMPACT_LEFT,   IMPACT_LEFT,   IMPACT_CENTER,
    IMPACT_RIGHT,  IMPACT_RIGHT,  IMPACT_CENTER, IMPACT_CENTER, IMPACT_CENTER};

Vec3 player_probe_offsets[2][3] = {{{0, 0, 1}, {3, 0, 0}, {-3, 0, 0}},
                                   {{0, 0, -1}, {3, 0, 0}, {-3, 0, 0}}};

int player_probe_indices[3] = {PLAYER_POINT_PROBE_A, PLAYER_POINT_PROBE_B,
                               PLAYER_POINT_PROBE_C};
