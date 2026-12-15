#include "timing.h"
#include "stages/bantam/motion.h"

#define TRACK(offset) ((KeyMotion *)(STAGE_BUFFER_ADDRESS + (offset)))
#define COLLISION(offset) ((CollisionModel *)(STAGE_BUFFER_ADDRESS + (offset)))
#define TRAIN_SOUND 0x11000c

void start_stage5_motion(int track, float frame, float speed)
{
    Task *parent = find_task(TASK_STAGE_EFFECTS);
#ifdef NONMATCHING
    if ((unsigned)track >= STAGE5_TRACK_COUNT) {
        return;
    }
#endif
    if (parent && !stage5_motion_tasks[track]) {
        int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
        /* @bug with no shared ID free, the original creates the task under
         * ID -1 */
#ifdef NONMATCHING
        if (id < 0) {
            return;
        }
#endif
        Stage5Motion *prop = (Stage5Motion *)create_task(
            parent, (TaskCallback)update_stage5_motion,
            (TaskCallback)draw_stage5_motion, (TaskCallback)init_stage5_motion,
            (TaskCallback)destroy_stage5_motion, sizeof(Stage5Motion), id, 0);
        prop->track = track;
        switch (track) {
        case BANTAM_NEG_Z:
            prop->motion = TRACK(0x15c8c8);
            break;
        case BANTAM_POS_Z:
            prop->motion = TRACK(0x15ca14);
            break;
        }
        stage5_motion_tasks[track] = &prop->task;
        prop->body = create_body(8, 1, 0, COLLISION(0x1419b4));
        prop->collision = create_collision_group(COLLISION(0x1427dc));
        prop->speed = speed * MOTION_STEP;
        prop->frame = frame;
        stage5_motion_position(prop->motion, (int)prop->frame, &prop->position);
        stage5_motion_rotation(prop->motion, (int)prop->frame, &prop->rotation);
        if (!attract_playback) {
            prop->sound =
                play_stage5_effect(&prop->task, TRAIN_SOUND, &prop->position);
        }
    }
}

void init_stage5_motion(Stage5Motion *prop)
{
    prop->state = STAGE_MOTION_START;
    prop->model = (Model *)(STAGE_BUFFER_ADDRESS + 0x10cb10);
    prop->textures = stage5_train_texture;
    prop->motion = 0;
    prop->frame = 0;
    prop->warned = 0;
}
