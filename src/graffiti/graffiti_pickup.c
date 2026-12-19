/* a graffiti pickup stands for one graffiti, by its index among the unlock
 * flags. object/area_pickup.inc supplies the rest of its functions */
#include "object/area_pickup.h"

/* GRAFFITI_PICKUP_ASSET is the pickup's player effect asset, which gives its
 * model, texture and motion. PICKUP_BODY_MASK is create_body's mask for the
 * pickup's body. a variant past LAST_BODY_VARIANT, graffiti_bodies' last, takes
 * the first body */
enum {
    GRAFFITI_PICKUP_ASSET = 19,
    PICKUP_BODY_MASK = 0x400,
    LAST_BODY_VARIANT = 2
};

void init_graffiti_pickup(AreaPickup *pickup, GraffitiSpawn *spawn)
{
#ifdef NONMATCHING
    pickup->task.flags |= TASK_DEFER_MATRIX;
#endif
    pickup->state = PICKUP_ACTIVE;
    pickup->spawn.graffiti = spawn;
    pickup->variant = spawn->variant;
    pickup->value.graffiti_id = spawn->index;
    pickup->position = spawn->position;
    pickup->scale = 1.0F;
    SET_PICKUP_ASSETS(GRAFFITI_PICKUP_ASSET);
    pickup->model = pickup->models[0];
    pickup->motion = pickup->motions[0];
    pickup->texture = pickup->textures[0];
    pickup->frame = 0.0F;
    njPushMatrixEx();
    translate(pickup->position.x, pickup->position.y, pickup->position.z);
    scale_matrix(pickup->scale, pickup->scale, pickup->scale);
    if (pickup->variant <= LAST_BODY_VARIANT) {
        pickup->body = create_body(PICKUP_BODY_MASK, 1, 0,
                                   graffiti_bodies[pickup->variant]);
    } else {
        pickup->body = create_body(PICKUP_BODY_MASK, 1, 0, graffiti_bodies[0]);
    }
    njPopMatrixEx();
    pickup->active = 1;
    pickup->effect = 0;
    register_graffiti_pickup(pickup);
}

#define PICKUP(name) name##_graffiti_pickup
#define PICKUP_MODE 1
#include "object/area_pickup.inc"
