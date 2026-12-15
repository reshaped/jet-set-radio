#include "stages/stage_time.h"
#include "event/attract.h"
#include "stages/benten/motion.h"
#include "stages/models.h"
#include "stages/benten/district.h"
#include "sound/ambient_sound.h"

#define TRAIN_SOUND 12

void trigger_stage3_motion(unsigned index, int result)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent && !attract_playback) {
        switch (index) {
        case 5:
            if (result & QUAD_FORWARD) {
                start_stage_motion(parent, 4);
            } else {
                start_stage_motion(parent, 1);
            }
            break;
        case 6:
            if (result & QUAD_FORWARD) {
                start_stage_motion(parent, 2);
            }
            break;
        case 7:
            if (result & QUAD_FORWARD) {
                start_stage_motion(parent, 3);
            }
            break;
        case 8:
            if (result & QUAD_FORWARD) {
                start_stage_motion(parent, 0);
            } else {
                start_stage_motion(parent, 5);
            }
            break;
        case 13:
            if (result & QUAD_FORWARD) {
                start_stage_motion(parent, 7);
            } else {
                start_stage_motion(parent, 6);
            }
            break;
        }
    }
}

/* update_stage3_lower_trains steps a byte offset beside the track, as the
 * original's loop does. common subexpression elimination, copy propagation
 * and strength reduction are off for it alone */
#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_strength_reduction off
void update_stage3_lower_trains(Task *task)
{
    int i, offset;
    if (!attract_playback) {
        if (!lower_trains_run(get_stage_cell())) {
            i = BENTEN_LOWER_POS_X;
            if (i <= BENTEN_LOWER_NEG_X) {
                offset = sizeof(Task *) * BENTEN_LOWER_POS_X;
                do {
                    Task *active =
                        *(Task **)((char *)stage_motion_tasks + offset);
                    if (active) {
                        delete_task(active);
                        /* the JP and EU releases clear the slot here. the
                         * US release leaves it for destroy_stage_motion */
#if defined(JGR_EU) || defined(JGR_JP)
                        *(Task **)((char *)stage_motion_tasks + offset) = 0;
#endif
                    }
                    ++i;
                    offset += sizeof(Task *);
                } while (i <= BENTEN_LOWER_NEG_X);
            }
        } else {
            start_stage_motion(task, 6);
            start_stage_motion(task, 7);
        }
    }
}
#pragma opt_propagation reset
#pragma opt_common_subs reset
#pragma opt_strength_reduction reset

#define TRACK(offset)                                                          \
    ((KeyMotion *)(STAGE_BUFFER_ADDRESS + STAGE3_OFFSET(offset)))
#define COLLISION(offset)                                                      \
    ((CollisionModel *)(STAGE_BUFFER_ADDRESS + STAGE3_OFFSET(offset)))

void start_stage_motion(Task *parent, int start_index)
{
    StageMotion *prop;
    int id;

    if (!stage_motion_active[stage_motion_starts[start_index].track]) {
        id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
        /* @bug with no shared ID free, the original creates the task under
         * ID -1 */
#ifdef NONMATCHING
        if (id < 0) {
            return;
        }
#endif
        prop = (StageMotion *)create_task(
            parent, (TaskCallback)update_stage_motion,
            (TaskCallback)draw_stage_motion, (TaskCallback)init_stage_motion,
            (TaskCallback)destroy_stage_motion, sizeof(StageMotion), id, 0);
#ifdef NONMATCHING
        if (!prop) {
            release_task_id(id);
            return;
        }
#endif
        switch (stage_motion_starts[start_index].track) {
        case BENTEN_UPPER_NEG_X:
            prop->motion = TRACK(0x2b5360);
            break;
        case BENTEN_UPPER_POS_X:
            prop->motion = TRACK(0x2c36cc);
            break;
        case BENTEN_LOWER_POS_X:
            prop->motion = TRACK(0x2c8d68);
            break;
        case BENTEN_LOWER_NEG_X:
            prop->motion = TRACK(0x2cdef4);
            break;
        }
#ifdef NONMATCHING
        prop->track = stage_motion_starts[start_index].track;
        stage_motion_tasks[prop->track] = &prop->task;
#else
        /* @bug prop->track is still 0 from create_task here, so every train
         * goes in stage_motion_tasks[0]. update_stage3_lower_trains then finds
         * no lower train to delete */
        stage_motion_tasks[prop->track] = &prop->task;
        prop->track = stage_motion_starts[start_index].track;
#endif
        stage_motion_active[prop->track] = 1;
        prop->body = create_body(8, 1, 0, COLLISION(0x275300));
        if (prop->track == BENTEN_LOWER_POS_X ||
            prop->track == BENTEN_LOWER_NEG_X) {
            prop->collision = create_collision_group(COLLISION(0x276128));
        } else {
            prop->collision = create_collision_group(COLLISION(0x2762fc));
        }
        prop->frame = stage_motion_starts[start_index].frame;
        stage_motion_position(prop->motion, (int)prop->frame, &prop->position);
        stage_motion_rotation(prop->motion, (int)prop->frame, &prop->rotation);
        if (!attract_playback) {
            prop->sound =
                play_object_sound(&prop->task, TRAIN_SOUND, &prop->position);
        }
    }
}

void init_stage_motion(StageMotion *prop)
{
    prop->state = STAGE_MOTION_START;
    prop->model = (Model *)(STAGE_BUFFER_ADDRESS + 0x1ce8dc);
    prop->textures = &stage3_set_718;
    prop->motion = TRACK(0x2b5360);
    prop->frame = 0;
    prop->warned = 0;
}
