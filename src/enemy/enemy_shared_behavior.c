#include "enemy/enemy_shared_effect.h"
#include "enemy/enemy_groups.h"
#include "player/player_contact_motion.h"

static BoundingSphere sphere = {{0, 0, 0}, 0.1F};
CollisionModel enemy_shared_sphere_model =
    BODY_MODEL(SHAPE_SPHERE, BODY_KNOCKDOWN, &sphere);

TaskCallback enemy_shared_states[] = {
    enemy_shared_effect_aim, enemy_effect_probe_line,
    enemy_effect_check_body, enemy_effect_check_ground,
    enemy_effect_place,      enemy_effect_advance_motion,
    enemy_effect_finish};
Angles enemy_shared_initial_angles = {0};
unsigned enemy_shared_reserved = 0;
