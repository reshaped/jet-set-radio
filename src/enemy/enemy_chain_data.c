/* nothing reads enemy_chain_sphere_model: a chain node never creates its
 * body */
#include "enemy/enemy_chain.h"
#include "enemy/enemy_groups.h"

#pragma aligndata8(sphere)
static BoundingSphere sphere = {{0, 0, 0}, 20};
CollisionModel enemy_chain_sphere_model = BODY_MODEL(SHAPE_SPHERE, 25, &sphere);

ChainState enemy_chain_states[] = {
    chain_wait_for_trigger,
    chain_countdown,
    chain_spawn_effect,
    chain_unlink_and_delete,
};
