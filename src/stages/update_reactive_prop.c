#include "timing.h"
#include "stages/view.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "stages/reactive_prop.h"
#include "sound/effect_call.h"
#include "system/member_offset.h"
#include "object/prop_items.h"
#include "enemy/enemy_impact.h"

/* a release drops three fading props, each FADING_SPREAD from the prop
 * along X, Z or both */
#define FADING_SPREAD 10.0F

/* the sway turns the prop about X and Z, in 1/65536 turns. the skater's
 * hit pushes the sway's speed by up to PUSH / 2 about each axis. the
 * speed and the sway each stay within SWAY_LIMIT either way. each tick
 * keeps DAMPING of the sway. the prop settles once the absolute sway and
 * speed about both axes sum below SETTLED */
#define PUSH 100.0F
#define SWAY_LIMIT 100.0F
#define DAMPING 0.95F
#define SETTLED 0.1F

/* create_prop_items drops the items this far above the prop */
#define ITEM_HEIGHT 15.0F

/* from this frame of track_b, the prop shows model_b */
#define MODEL_B_FRAME 6.0F

static inline void spawn_fading_props(ReactiveProp *prop)
{
    create_fading_prop(&prop->task, prop->position.x + FADING_SPREAD,
                       prop->position.y, prop->position.z + FADING_SPREAD);
    create_fading_prop(&prop->task, prop->position.x + (-FADING_SPREAD),
                       prop->position.y, prop->position.z + FADING_SPREAD);
    create_fading_prop(&prop->task, prop->position.x, prop->position.y,
                       prop->position.z + (-FADING_SPREAD));
}

void update_reactive_prop(ReactiveProp *prop)
{
    Hit *hit;
    Vec3 *source;
    Vec3 delta;
    /* nothing reads x, dz or current after its store */
    int x, z;
    float last, current;
    int priority_offset;
    float dz;

    switch (prop->state) {
    case REACTIVE_IDLE:
        /* the skater's hit ends the walk of prop->hits whether or not
         * sway_enabled is set. a tagged hit after it goes unread */
        hit = prop->hits;
        if (hit) {
            /* priority lies past the 60 bytes MOV.L's displacement reaches,
             * so its read takes the offset in a register. the original
             * loads that register once, before the walk */
            priority_offset = MEMBER_OFFSET(ReactiveProp, priority);
            do {
                if (hit->id == TASK_PLAYER) {
                    if (prop->sway_enabled) {
                        source = get_stage_reference();
                        delta.x = source->x - prop->position.x;
                        delta.y = source->y - prop->position.y;
                        delta.z = source->z - prop->position.z;
                        njPushMatrixEx();
                        rotate_y(-prop->rotation.y);
                        transform_vector(&delta, &delta);
                        njPopMatrixEx();
                        njUnitVector(&delta);
                        prop->velocity.x += delta.z * PUSH / 2.0F;
                        prop->velocity.z += delta.x * PUSH / 2.0F;
                        prop->velocity.x = prop->velocity.x > SWAY_LIMIT
                                               ? SWAY_LIMIT
                                               : prop->velocity.x;
                        prop->velocity.z = prop->velocity.z > SWAY_LIMIT
                                               ? SWAY_LIMIT
                                               : prop->velocity.z;
                        prop->velocity.x = prop->velocity.x < -SWAY_LIMIT
                                               ? -SWAY_LIMIT
                                               : prop->velocity.x;
                        prop->velocity.z = prop->velocity.z < -SWAY_LIMIT
                                               ? -SWAY_LIMIT
                                               : prop->velocity.z;
                    }
                    break;
                }
                switch (hit->tag) {
                case TAG_PROP_MOTION:
                    if (prop->reacts_to_motion_tag) {
                        prop->state = REACTIVE_START_MOTION;
                    }
                    break;
                case TAG_PROP_RELEASE:
                    if (*(int *)((char *)prop + priority_offset)) {
                        prop->state = REACTIVE_RELEASE;
                    }
                    break;
                case TAG_PROP_DELAYED_RELEASE:
                    if (prop->reacts_to_delayed_release_tag) {
                        prop->state = REACTIVE_START_DELAY;
                    }
                    break;
                }
                hit = hit->next;
            } while (hit);
        }
        if (prop->sway_enabled) {
            prop->settled = fabsf(prop->sway.x) + fabsf(prop->velocity.x) +
                                fabsf(prop->sway.z) + fabsf(prop->velocity.z) <
                            SETTLED;
            if (!prop->settled) {
                prop->sway.x += prop->velocity.x;
                prop->sway.z += prop->velocity.z;
                prop->sway.x *= DAMPING;
                prop->sway.z *= DAMPING;
                prop->sway.x =
                    prop->sway.x > SWAY_LIMIT ? SWAY_LIMIT : prop->sway.x;
                prop->sway.z =
                    prop->sway.z > SWAY_LIMIT ? SWAY_LIMIT : prop->sway.z;
                prop->sway.x =
                    prop->sway.x < -SWAY_LIMIT ? -SWAY_LIMIT : prop->sway.x;
                prop->sway.z =
                    prop->sway.z < -SWAY_LIMIT ? -SWAY_LIMIT : prop->sway.z;
                prop->rotation.x += prop->sway.x;
                prop->rotation.z += prop->sway.z;
                z = prop->placement->rotation.z - prop->rotation.z;
                prop->velocity.x =
                    prop->spring *
                    (x = prop->placement->rotation.x - prop->rotation.x);
                prop->velocity.z = prop->spring * (dz = z);
            } else {
                prop->sway.x = prop->sway.z = 0;
                prop->velocity.x = prop->velocity.z = 0;
            }
        }
        prepare_reactive_prop(prop);
        break;
    case REACTIVE_RELEASE:
        spawn_fading_props(prop);
        if (!prop->sound) {
            START_EFFECT(prop->sound, EFFECT_POSITIONAL, &prop->task,
                         &prop->position, BANK_ENEMY_MIDI, 16);
        }
        prop->reacts_to_motion_tag = prop->reacts_to_delayed_release_tag =
            prop->priority = 0;
        prop->near_model = prop->model_c;
        prop->far_model = prop->alt_c;
        prop->textures = prop->textures_c;
        prop->track = prop->track_c;
        prop->collision = prop->alt_collision;
        prop->state = REACTIVE_RESET;
        /* fall through */
    case REACTIVE_RESET:
        prop->state = REACTIVE_IDLE;
        prepare_reactive_prop(prop);
        break;
    case REACTIVE_START_DELAY:
        prop->reacts_to_motion_tag = prop->reacts_to_delayed_release_tag = 0;
        prop->track = 0;
        prop->frame = 0.0F;
        prop->state = REACTIVE_WAIT;
        create_prop_items(&prop->task, prop->position.x,
                          prop->position.y + ITEM_HEIGHT, prop->position.z);
        /* fall through */
    case REACTIVE_WAIT:
        prop->frame += prop->speed;
        if (prop->frame > 3 * GAME_TICKS_PER_SECOND) {
            prop->near_model = prop->model_b;
            prop->far_model = prop->alt_b;
            prop->textures = prop->textures_b;
            spawn_fading_props(prop);
            if (!prop->sound) {
                START_EFFECT(prop->sound, EFFECT_POSITIONAL, &prop->task,
                             &prop->position, BANK_ENEMY_MIDI, 16);
            }
            prop->state = REACTIVE_IDLE;
        }
        prepare_reactive_prop(prop);
        break;
    case REACTIVE_START_MOTION:
        create_prop_effect(&prop->task, prop->position.x, prop->position.y,
                           prop->position.z);
        create_enemy_prop(&prop->task, prop->position.x, prop->position.y,
                          prop->position.z);
        if (!prop->sound) {
            START_EFFECT(prop->sound, EFFECT_POSITIONAL, &prop->task,
                         &prop->position, BANK_ENEMY_MIDI, 16);
        }
        prop->reacts_to_motion_tag = 0;
        prop->reacts_to_delayed_release_tag = 0;
        prop->textures = prop->textures_b;
        prop->track = prop->track_b;
        prop->collision = 0;
        prop->hits = 0;
        prop->frame = 0.0F;
        if (prop->track) {
            prop->state = REACTIVE_PLAY_MOTION;
        } else {
            prop->collision = prop->main_collision;
            prop->state = REACTIVE_IDLE;
        }
        prepare_reactive_prop(prop);
        break;
    case REACTIVE_PLAY_MOTION:
        prop->frame += prop->speed;
        if (prop->frame > MODEL_B_FRAME) {
            prop->near_model = prop->model_b;
            prop->far_model = prop->alt_b;
        }
        if (prop->frame > prop->track->frames - 2) {
            prop->state = REACTIVE_FINISH_MOTION;
        }
        prepare_reactive_prop(prop);
        break;
    case REACTIVE_FINISH_MOTION:
        prop->frame += prop->speed;
        if ((current = prop->frame) > (last = prop->track->frames - 1)) {
            prop->frame = last;
            prop->collision = prop->main_collision;
            prop->state = REACTIVE_IDLE;
        }
        prepare_reactive_prop(prop);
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
