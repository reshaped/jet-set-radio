#include "timing.h"
#include "stages/view.h"
#include "stages/grind_square/animated.h"
#include "collision/motion_call.h"

/* PLAY(n) plays sound PLATFORM_SOUND + n into slot n of the platform's
 * sounds */
#define PLATFORM_SOUND 0x10002d

/* a stage reference below LOW_Y and within 150 units horizontally makes the
 * platform play back. after a ride, the platform rewinds once the reference
 * drops below LOW_Y */
#define NEAR_DISTANCE_SQ 22500.0F
#define LOW_Y 50.0F

/* the platform collides and queues its draw for replay within 500 units of
 * the stage reference */
#define ACTIVE_DISTANCE_SQ 250000.0F

#define SOUND_SLOT(p, offset)                                                  \
    (*(SoundEffect **)((char *)(p)->sounds + (offset)))
#define PLAY(n)                                                                \
    if (!prop->sounds[n])                                                      \
    prop->sounds[n] = play_stage6_effect(&prop->task, PLATFORM_SOUND + n,      \
                                         &stage6_prop_sound_position)

void update_stage6_animated(Stage6Animated *prop)
{
    float reference_distance_sq = stage_reference_distance_sq(&prop->position);
    Vec3 *ref = get_stage_reference();
    float x = ref->x - prop->position.x;
    float z = ref->z - prop->position.z;
    float horizontal_distance_sq = x * x + z * z;
    float last;
    int i;
    int offset;

    switch (prop->state) {
    case PLATFORM_INIT:
        prop->frame = (float)PLATFORM_REST_FRAME;
        prop->state = PLATFORM_WAIT;
        break;
    case PLATFORM_WAIT:
        if (prop->body_hits) {
            if (prop->body_hits->id == TASK_PLAYER) {
                PLAY(2);
                prop->state = PLATFORM_RIDE;
            }
        } else if (ref->y < LOW_Y &&
                   horizontal_distance_sq < NEAR_DISTANCE_SQ) {
            PLAY(0);
            prop->state = PLATFORM_APPROACH;
        }
        break;
    case PLATFORM_APPROACH:
        prop->frame -= MOTION_STEP;
        if (prop->frame < 0.0F) {
            prop->frame = 0;
            if (prop->sounds[0]) {
                delete_task(&prop->sounds[0]->task);
                prop->sounds[0] = 0;
            }
            prop->state = PLATFORM_READY;
        }
        break;
    case PLATFORM_READY:
        if (prop->body_hits) {
            if (prop->body_hits->id == TASK_PLAYER) {
                PLAY(0);
                prop->state = PLATFORM_RETURN;
            }
        } else if (horizontal_distance_sq > NEAR_DISTANCE_SQ) {
            PLAY(0);
            prop->state = PLATFORM_RETURN;
        }
        break;
    case PLATFORM_RETURN:
        prop->frame += MOTION_STEP;
        if (prop->frame > (float)PLATFORM_REST_FRAME) {
            prop->frame = (float)PLATFORM_REST_FRAME;
            if (prop->sounds[0]) {
                delete_task(&prop->sounds[0]->task);
                prop->sounds[0] = 0;
            }
            PLAY(1);
            prop->state = PLATFORM_WAIT;
        }
        break;
    case PLATFORM_RIDE:
        prop->frame += MOTION_STEP;
        if (prop->frame >= (float)PLATFORM_SOUND_FRAME &&
            prop->frame + -MOTION_STEP < (float)PLATFORM_SOUND_FRAME) {
            if (!prop->sounds[3]) {
                SoundEffect *effect =
                    play_stage6_effect(&prop->task, PLATFORM_SOUND + 3,
                                       &stage6_prop_sound_position);
                /* the original stores the handle twice */
                prop->sounds[3] = effect;
                prop->sounds[3] = effect;
            }
        }
        last = prop->motion->frames + (-MOTION_STEP);
        if (prop->frame > last) {
            prop->frame = last;
            prop->state = PLATFORM_WAIT_RESET;
        }
        break;
    case PLATFORM_WAIT_RESET:
        if (ref->y < LOW_Y) {
            PLAY(2);
            prop->state = PLATFORM_REWIND;
        }
        break;
    case PLATFORM_REWIND:
        prop->frame -= 2 * MOTION_STEP;
        if (prop->frame < (float)PLATFORM_REST_FRAME) {
            prop->frame = (float)PLATFORM_REST_FRAME;
            PLAY(3);
            prop->state = PLATFORM_WAIT;
        }
        break;
    case PLATFORM_REMOVE:
        delete_task(&prop->task);
        break;
    }

    motion_points(prop->model, prop->motion, prop->frame, &stage6_prop_joint);
    stage6_prop_sound_position.x =
        prop->position.x + stage6_prop_joint_position.x;
    stage6_prop_sound_position.y =
        prop->position.y + stage6_prop_joint_position.y;
    stage6_prop_sound_position.z =
        prop->position.z + stage6_prop_joint_position.z;
    i = 0;
    offset = i;
    do {
        if (SOUND_SLOT(prop, offset)) {
            position_stage6_effect(SOUND_SLOT(prop, offset),
                                   &stage6_prop_sound_position);
            if (SOUND_SLOT(prop, offset)->finished) {
                delete_task(&SOUND_SLOT(prop, offset)->task);
                SOUND_SLOT(prop, offset) = 0;
            }
        }
        ++i;
        offset += sizeof(*prop->sounds);
    } while (i < 4);
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (reference_distance_sq < ACTIVE_DISTANCE_SQ) {
        queue_prop_draw(&prop->task, prop->textures, prop->model, prop->motion,
                        prop->frame);
        REGISTER_MOTION(collision_call, prop->collision, prop->motion,
                        prop->frame, &prop->hits, prop->task.id);
        REGISTER_MOTION(body_call, prop->body, prop->motion, prop->frame,
                        &prop->body_hits, prop->task.id);
    }
    njPopMatrixEx();
}
