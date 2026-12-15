#include "timing.h"
#include "stages/bantam/motion.h"
#include "stages/stage_targets.h"
#include "collision/motion_call.h"

#define COLLISION_DISTANCE_SQ 360000.0F
#define WARNING_DISTANCE_SQ 90000.0F
#define WARNING_SOUND 0x10002b

/* common subexpression elimination is off for update_stage5_motion, the
 * file's one function */
#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void update_stage5_motion(Stage5Motion *prop)
{
    Vec3 ahead;

    switch (prop->state) {
    case STAGE_MOTION_START:
        prop->state = STAGE_MOTION_PLAY;
        break;
    case STAGE_MOTION_PLAY:
        prop->frame += prop->speed;
        if (prop->frame >= prop->motion->frames + (-MOTION_STEP)) {
            prop->state = STAGE_MOTION_REMOVE;
        }
        break;
    case STAGE_MOTION_REMOVE:
        delete_task(&prop->task);
        break;
    }
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    stage5_motion_position(prop->motion, (int)prop->frame, &prop->position);
    stage5_motion_rotation(prop->motion, (int)prop->frame, &prop->rotation);
    if (stage_reference_distance_sq(&prop->position) < COLLISION_DISTANCE_SQ) {
        REGISTER_MOTION(body_track_call, prop->body, prop->motion, prop->frame,
                        &prop->body_hits, prop->task.id);
        REGISTER_MOTION(collision_track_call, prop->collision, prop->motion,
                        prop->frame, &prop->hits, prop->task.id);
    }
    add_target_contact(&prop->position);
    if (!attract_playback) {
        position_stage5_effect(prop->sound, &prop->position);
    }

    /* the warning looks GAME_TICKS_PER_SECOND frames of the motion ahead,
     * whatever the speed. that is a second at speed 1 outside PAL50 */
    if (prop->frame + GAME_TICKS_PER_SECOND <
            prop->motion->frames + (-MOTION_STEP) &&
        find_task(TASK_PLAYER)) {
        stage5_motion_position(
            prop->motion, (int)(prop->frame + GAME_TICKS_PER_SECOND), &ahead);
        if (stage_reference_distance_sq(&ahead) < WARNING_DISTANCE_SQ) {
            if (!prop->warned) {
                play_stage5_effect(&prop->task, WARNING_SOUND, &ahead);
                prop->warned = 1;
            }
        } else {
            prop->warned = 0;
        }
    }
}
