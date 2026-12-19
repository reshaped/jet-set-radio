#include "timing.h"
#include "runtime.h"
#include "event/attract.h"
#include "stages/bounce_prop.h"
#include "object/area.h"
#include "collision/contact.h"
#include "stages/shibuya/spawn.h"

#define REBOUND 1.5F

Task *create_bounce_prop(Task *parent, StageObjectPlacement *placement,
                         int sound)
{
    BounceProp *prop = 0;
    int id = reserve_task_id(TASK_CONTACT_PROP_FIRST, TASK_CONTACT_PROP_LAST);
    if (id >= 0) {
        prop = (BounceProp *)create_task_with_arg(
            parent, (TaskCallback)update_bounce_prop,
            (TaskCallback)draw_bounce_prop, (TaskInit)init_bounce_prop,
            (TaskCallback)destroy_bounce_prop, sizeof(BounceProp), id,
            placement, PROP_DRAW_FLAGS);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

Task *create_stage1_bounce_prop(Task *parent, StageObjectPlacement *placement,
                                int sound)
{
    BounceProp *prop =
        (BounceProp *)create_bounce_prop(parent, placement, sound);
    if (prop) {
        prop->sound_bank = BANK_STAGE_MIDI;
    }
    return (Task *)prop;
}

void init_bounce_prop(BounceProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = BOUNCE_IDLE;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->bounds.radius = 0.5F;
    /* create_bounce_prop replaces this with its sound argument */
    prop->sound_id = 28;
    prop->sound_bank = BANK_STAGE_SHOT;
    prop->sound = 0;
    prop->sphere = create_sphere(prop->task.id);
    place_bounce_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
    prepare_bounce_prop(prop);
}

void destroy_bounce_prop(BounceProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    if (prop->sphere) {
        free_sphere(prop->sphere);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
    if (prop->placement->flags & PLACEMENT_LINKED) {
        prop->placement->flags &= ~PLACEMENT_LINKED;
        prop->placement->data.linked = 0;
    }
}

#pragma opt_common_subs off
void update_bounce_prop(BounceProp *prop)
{
    Hit *hit;
    switch (prop->state) {
    case BOUNCE_IDLE:
        if (prop->placement->flags & PLACEMENT_LINKED) {
            AreaTask *area = (AreaTask *)prop->placement->data.linked;
            /* PLACEMENT_LINKED comes with the area task in data.linked, as
             * spawn_stage2_group3 sets them. without one, the original
             * leaves hit unset */
            if (area) {
                hit = area->hits;
            }
#ifndef __MWERKS__
            else {
                hit = 0;
            }
#endif
        } else {
            hit = prop->hits;
        }
        if (hit) {
            PairHit *pair = (PairHit *)hit->data;
            float speed = pair->other_speed;
            prop->timer = 0;
            prop->velocity.x = speed * pair->other_direction.x * MOTION_STEP;
            prop->velocity.z = speed * pair->other_direction.z * MOTION_STEP;
            prop->velocity.y = speed * (0.5F * MOTION_STEP);
            prop->spin.x =
                (rand() / RAND_RANGE) * (600.0F * (float)MOTION_STEP);
            prop->spin.y =
                (rand() / RAND_RANGE) * (800.0F * (float)MOTION_STEP);
            prop->spin.z =
                (rand() / RAND_RANGE) * (1000.0F * (float)MOTION_STEP);
            prop->object_state = 0;
            if (!prop->sound && !attract_playback && prop->sound_id >= 0) {
                prop->sound = play_effect(0, &prop->task, &prop->position,
                                          prop->sound_bank, prop->sound_id, -1);
            }
            prop->state = BOUNCE_AIRBORNE;
        }
        prepare_bounce_prop(prop);
#ifdef NONMATCHING
        /* Shibuya and Kogane place these under the stationary effects
         * parent. A hit changes velocity now and position next tick. */
        if (prop->state == BOUNCE_IDLE && prop->task.parent &&
            prop->task.parent->id == TASK_STAGE_EFFECTS) {
            prop->task.flags |= TASK_AT_REST;
        } else {
            prop->task.flags &= ~TASK_AT_REST;
        }
#endif
        break;
    case BOUNCE_AIRBORNE:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x = prop->spin.x + prop->rotation.x;
        prop->rotation.y = prop->spin.y + prop->rotation.y;
        prop->rotation.z = prop->spin.z + prop->rotation.z;
        if (prop->velocity.y < 0 && prop->contacts) {
            int spin;
            SphereHit *contact = (SphereHit *)prop->contacts->data;
            prop->velocity.x +=
                contact->plane.normal.x * fabsf(prop->velocity.x) * REBOUND;
            prop->velocity.y +=
                contact->plane.normal.y * fabsf(prop->velocity.y) * REBOUND;
            prop->velocity.z +=
                contact->plane.normal.z * fabsf(prop->velocity.z) * REBOUND;
            spin = prop->spin.x = -500;
            prop->spin.y = 200;
            prop->spin.z = spin;
        }
        if (prop->timer > 2 * GAME_TICKS_PER_SECOND) {
            prop->state = BOUNCE_REMOVE;
        }
        prepare_bounce_prop(prop);
        break;
    case BOUNCE_FALL:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        if (prop->timer > 2 * GAME_TICKS_PER_SECOND) {
            prop->state = BOUNCE_REMOVE;
        }
        prepare_bounce_prop(prop);
        break;
    case BOUNCE_REMOVE:
        delete_task(&prop->task);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else {
            position_effect(prop->sound, &prop->position);
        }
    }
}

#pragma opt_common_subs on
void draw_bounce_prop(BounceProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        begin_prop_draw(&prop->task);
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_easy(prop->model, range_a_limit);
        end_prop_draw(&prop->task);
    }
}
