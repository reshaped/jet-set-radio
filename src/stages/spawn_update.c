/* the sound starts when the stage reference comes within range inside the
 * cone. it can start again only after the reference leaves the range */
#include "stages/view.h"
#include "event/attract.h"
#include "draw/matrix.h"
#include "sound/effect_call.h"
#include "stages/spawn_task.h"
#include "stages/stage_targets.h"
#include "motion/motion.h"

/* each tick of a pulse moves both models' scale by PULSE_STEP, out to
 * PULSE_PEAK and back to 1 */
#define PULSE_STEP 0.25F
#define PULSE_PEAK 3.0F

void update_stage_spawn(SpawnTask *child)
{
    Vec3 point = stage_spawn_probe;
    Vec3 second, first;
    Vec3 position;
    Angles rotation;
    unsigned last;

    switch (child->state) {
    case SPAWN_WAIT:
        njSetCnkCurrentMotion(child->motion, child->frame);
        njGetCnkMotionTranslate(&position, 0);
        child->position.x = position.x;
        child->position.y = position.y;
        child->position.z = position.z;
        prepare_stage_spawn(child);
        break;
    case SPAWN_PLAY:
        njSetCnkCurrentMotion(child->motion, child->frame);
        njGetCnkMotionTranslate(&position, 0);
        child->position.x = position.x;
        child->position.y = position.y;
        child->position.z = position.z;
        njGetCnkMotionRotate(&rotation, 0);
        child->rotation.x = rotation.x;
        child->rotation.y = rotation.y;
        child->rotation.z = rotation.z;
        if (!child->sound && !attract_playback) {
            Vec3 *reference = get_stage_reference();
            float x = reference->x - position.x;
            float y = reference->y - position.y;
            float z = reference->z - position.z;
            if (x * x + y * y + z * z < child->sound_range_squared) {
                if (child->armed) {
                    float left, right;
                    njPushMatrix(0);
                    njUnitMatrix(0);
                    rotate_y(child->rotation.y + child->sound_angle / 2);
                    transform_point(&point, &first);
                    rotate_y(-child->sound_angle);
                    transform_point(&point, &second);
                    njPopMatrix(1);
                    /* the reference must lie between the two rotated rays */
                    right = z * first.x - x * first.z;
                    left = second.z * x - second.x * z;
                    if (left > 0 && right > 0) {
                        START_EFFECT(child->sound, 0, &child->task,
                                     &child->position, 17, child->sound_id);
                        child->armed = 0;
                        if (child->has_pair) {
                            child->pulse = PULSE_EXPAND;
                        }
                    }
                }
            } else {
                child->armed = 1;
            }
        }
        child->frame += child->speed;
        last = child->motion->frames - 1;
        if (child->frame > last) {
            switch (child->mode) {
            case SPAWN_LOOP:
            case SPAWN_TRIGGER_LOOP:
                child->frame = 0;
                break;
            case SPAWN_HOLD:
            case SPAWN_TRIGGER_HOLD:
                child->frame = last;
                child->state = SPAWN_STOP;
                break;
            case SPAWN_ONCE:
            case SPAWN_TRIGGER_ONCE:
                child->frame = last;
                child->state = SPAWN_REMOVE;
                break;
            }
        }
        prepare_stage_spawn(child);
        break;
    case SPAWN_STOP:
        prepare_stage_spawn(child);
        break;
    case SPAWN_REMOVE:
        child->spawn->child = 0;
        delete_task(&child->task);
        break;
    }

    /* the paired models expand and contract together when the sound starts */
    switch (child->pulse) {
    case PULSE_IDLE:
        break;
    case PULSE_EXPAND:
        child->left->scale.x += PULSE_STEP;
        child->left->scale.y += PULSE_STEP;
        child->left->scale.z += PULSE_STEP;
        child->right->scale.x += PULSE_STEP;
        child->right->scale.y += PULSE_STEP;
        child->right->scale.z += PULSE_STEP;
        if (child->left->scale.x > PULSE_PEAK) {
            child->left->scale.x = child->left->scale.y = child->left->scale.z =
                child->right->scale.x = child->right->scale.y =
                    child->right->scale.z = PULSE_PEAK;
            child->pulse = PULSE_CONTRACT;
        }
        break;
    case PULSE_CONTRACT:
        child->left->scale.x -= PULSE_STEP;
        child->left->scale.y -= PULSE_STEP;
        child->left->scale.z -= PULSE_STEP;
        child->right->scale.x -= PULSE_STEP;
        child->right->scale.y -= PULSE_STEP;
        child->right->scale.z -= PULSE_STEP;
        if (child->left->scale.x < 1.0F) {
            child->left->scale.x = child->left->scale.y = child->left->scale.z =
                child->right->scale.x = child->right->scale.y =
                    child->right->scale.z = 1.0F;
            child->pulse = PULSE_IDLE;
        }
        break;
    }
    if (child->sound) {
        if (child->sound->finished) {
            delete_task(&child->sound->task);
            child->sound = 0;
        } else {
            position_effect(child->sound, &child->position);
        }
    }
}
