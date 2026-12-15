#include "stages/stage_parents.h"
#include "runtime.h"
#include "stages/bantam/motion.h"

#define TRAIN_ODDS 150.0F
#define TRACK_CHOICES 2.0F

void update_stage5_random_motion(Task *task);

void play_stage5_motion(int track, float frame, float speed)
{
    start_stage5_motion(track, frame, speed);
}

/* common subexpression elimination is off from here to the file's end */
#pragma opt_common_subs off
void start_stage5_random_motion(void)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent && !find_task(TASK_STAGE5_MOTION)) {
        create_task(parent, update_stage5_random_motion, 0, 0, 0,
                    sizeof(RootTask), TASK_STAGE5_MOTION, 0);
    }
}

void stop_stage5_random_motion(void)
{
    Task *task = find_task(TASK_STAGE5_MOTION);
    if (task) {
        delete_task(task);
    }
}

void update_stage5_random_motion(Task *task)
{
    /* with odds of 1 in TRAIN_ODDS, each tick tries to start a train on a
     * random track. the train starts at its first frame and plays a frame a
     * tick */
    if (rand() / RAND_RANGE * TRAIN_ODDS < 1.0F) {
        start_stage5_motion((int)(rand() / RAND_RANGE * TRACK_CHOICES), 0, 1);
    }
}
