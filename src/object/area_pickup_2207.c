#include "timing.h"
#include "object/area_pickup.h"

#define GROW_STEP 0.1F
#define RESPAWN_TICKS (120 * GAME_TICKS_PER_SECOND)
#define HIT_DISTANCE_SQ 1600
#define NEAR_DISTANCE_SQ 4900

void prepare_spray_can(SprayCan *item);

void init_transient_spray_can(SprayCan *item, SprayCanSpawn *spawn)
{
    init_spray_can(item, spawn);
    item->transient = 1;
}

static inline void place_pickup(SprayCan *item)
{
    translate(item->position.x, item->position.y, item->position.z);
    scale_matrix(item->scale, item->scale, item->scale);
}

void init_spray_can(SprayCan *item, SprayCanSpawn *spawn)
{
    CollisionModel *shape;
#ifdef NONMATCHING
    item->task.flags |= TASK_DEFER_MATRIX;
#endif
    item->state = SPRAY_CAN_ACTIVE;
    item->variant = spawn->variant;
    item->position = spawn->position;
    item->scale = 0;
    item->transient = 0;
    if (!item->variant) {
        item->far_model = player_effect_models[8];
        item->near_model = player_effect_models[10];
        item->extra_model = player_effect_models[12];
        item->far_textures = effect_texture(8);
        item->near_textures = effect_texture(10);
        item->far_motion = player_effect_motions[8];
        item->near_motion = player_effect_motions[10];
        item->extra_motion = player_effect_motions[12];
        shape = &spray_can_body_0;
    } else {
        item->far_model = player_effect_models[9];
        item->near_model = player_effect_models[11];
        item->extra_model = player_effect_models[13];
        item->far_textures = effect_texture(9);
        item->near_textures = effect_texture(11);
        item->far_motion = player_effect_motions[9];
        item->near_motion = player_effect_motions[11];
        item->extra_motion = player_effect_motions[13];
        shape = &spray_can_body_1;
    }
    item->model = item->far_model;
    item->motion = item->far_motion;
    item->textures = item->far_textures;
    item->frame = 0;
    item->timer = 0;
    item->sound_id = 1;
    item->sound = 0;
    njPushMatrixEx();
    place_pickup(item);
    item->body = create_body(2, 1, 0, shape);
    njPopMatrixEx();
    prepare_spray_can(item);
}

void destroy_spray_can(SprayCan *item)
{
    if (item->body) {
        free_body(item->body);
    }
    release_task_id(item->task.id);
}

void update_spray_can(SprayCan *item)
{
    switch (item->state) {
    case SPRAY_CAN_ACTIVE:
        item->frame += MOTION_STEP;
        if (item->frame >= item->motion->frames) {
            item->frame = 0;
        }
        item->scale += GROW_STEP;
        if (item->scale >= 1) {
            item->scale = 1;
        }
        if (item->hits && item->hits->id == TASK_PLAYER) {
            record_spray_can_pickup();
            item->scale = 0;
            item->frame = 0;
            item->state = (unsigned char)(item->transient ? SPRAY_CAN_REMOVE
                                                          : SPRAY_CAN_RESPAWN);
        }
        prepare_spray_can(item);
        break;
    case SPRAY_CAN_RESPAWN:
        item->timer++;
        if (item->timer >= RESPAWN_TICKS) {
            item->timer = 0;
            item->hits = 0;
            item->state = SPRAY_CAN_ACTIVE;
        }
        break;
    case SPRAY_CAN_REMOVE:
        delete_task(&item->task);
        break;
    }
    if (item->sound && item->sound->finished) {
        delete_task(&item->sound->task);
        item->sound = 0;
    }
}

void draw_spray_can(SprayCan *item)
{
    if (item->state == SPRAY_CAN_ACTIVE &&
        in_range_a(item->position.x, item->position.z) &&
        in_view_a(&item->position)) {
        begin_prop_draw(&item->task);
        place_pickup(item);
        njControl3D(0);
        njSetTexture(item->textures);
        draw_motion(item->model, item->motion, item->frame, MESH_TOON);
        end_prop_draw(&item->task);
    }
}

void prepare_spray_can(SprayCan *item)
{
    if (item->body) {
        if (item->state == SPRAY_CAN_ACTIVE) {
            if (stage_reference_distance_sq(&item->position) <
                HIT_DISTANCE_SQ) {
                register_body(item->body, &item->hits, item->task.id);
            } else {
                item->hits = 0;
            }
        } else {
            item->hits = 0;
        }
    }
    if (camera_distance_squared(&item->position) > NEAR_DISTANCE_SQ) {
        item->model = item->far_model;
        item->textures = item->far_textures;
        item->motion = item->far_motion;
    } else {
        item->model = item->near_model;
        item->textures = item->near_textures;
        item->motion = item->near_motion;
    }
}
