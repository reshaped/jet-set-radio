#include "object/area_pickup.h"

void init_temporary_item(AreaPickup *pickup, HealthSpawn *spawn)
{
    init_item_pickup(pickup, spawn);
    pickup->value.temporary = 1;
}

void init_item_pickup(AreaPickup *pickup, HealthSpawn *spawn)
{
    CollisionModel *body;
#ifdef NONMATCHING
    pickup->task.flags |= TASK_DEFER_MATRIX;
#endif
    pickup->state = PICKUP_ACTIVE;
    pickup->spawn.item = spawn;
    pickup->variant = spawn->variant;
    pickup->position = spawn->position;
    pickup->scale = 1.0F;
    pickup->value.temporary = 0;
    if (!pickup->variant) {
        SET_PICKUP_ASSETS(EFFECT_SMALL_HEALTH);
        body = &small_health_body;
    } else {
        SET_PICKUP_ASSETS(EFFECT_LARGE_HEALTH);
        body = &large_health_body;
    }
    pickup->model = pickup->models[0];
    pickup->motion = pickup->motions[0];
    pickup->texture = pickup->textures[0];
    pickup->frame = 0.0F;
    pickup->active = 1;
    pickup->effect = 0;
    njPushMatrixEx();
    translate(pickup->position.x, pickup->position.y, pickup->position.z);
    scale_matrix(pickup->scale, pickup->scale, pickup->scale);
    pickup->body = create_body(0x200, 1, 0, body);
    njPopMatrixEx();
    register_item_pickup(pickup);
}

#define PICKUP(name) name##_item_pickup
#define PICKUP_MODE 0
#include "object/area_pickup.inc"
