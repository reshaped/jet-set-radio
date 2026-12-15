#include "timing.h"
#include "stages/view.h"
#include "event/attract.h"
#include "stages/benten/props.h"

void init_stage3_knock_prop(Stage3KnockProp *prop, void *arg)
{
    Stage3Placement *placement = (Stage3Placement *)arg;
    int i = placement->index;
    prop->placement = placement;
    prop->model = stage3_group5_models[i];
    prop->textures = stage3_group5_textures[i];
    prop->uv = stage3_group5_uv[i];
    prop->body = create_body(16, 1, 0, stage3_group5_collision[i]);
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->bounds.radius = 10.0F;
    prop->sound_id = 28;
    prop->sound = 0;
    prepare_stage3_knock_prop(prop);
}

void destroy_stage3_knock_prop(Stage3KnockProp *prop)
{
    free_body(prop->body);
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

void update_stage3_knock_prop(Stage3KnockProp *prop)
{
    switch (prop->state) {
    case STAGE3_KNOCK_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            PairHit *hit = (PairHit *)prop->hits->data;
            float speed = hit->other_speed;
            prop->timer = 0;
            prop->velocity.x = speed * hit->other_direction.x * 1.2F;
            prop->velocity.y = speed * 0.6F;
            prop->velocity.z = speed * hit->other_direction.z * 1.2F;
            prop->spin.x = 300;
            prop->spin.y = 400;
            prop->spin.z = 500;
            /* nothing assigns sound after init, so the test reduces to
             * !attract_playback. nothing reads sound_id either */
            if (!prop->sound && !attract_playback) {
                ++prop->state;
            }
        }
        prepare_stage3_knock_prop(prop);
        break;
    case STAGE3_KNOCK_AIRBORNE:
        ++prop->timer;
        prop->velocity.y -= 0.098F * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        if (prop->timer > GAME_TICKS_PER_SECOND) {
            prop->state = STAGE3_KNOCK_REMOVE;
        }
        prepare_stage3_knock_prop(prop);
        break;
    case STAGE3_KNOCK_REMOVE:
        delete_task(&prop->task);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else if (prop->sound) {
            position_effect(prop->sound, &prop->position);
        }
    }
}

void draw_stage3_knock_prop(Stage3KnockProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z)) {
        if (prop->uv) {
            update_uv_animation(prop->model, prop->uv);
        }
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        njCnkEasyDrawObject(prop->model);
    }
}
