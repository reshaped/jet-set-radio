#include "object/stage_play.h"
#include "player/player.h"
#include "graffiti/graffiti_strokes.h"

/* the progress a stroke task adds each tick. a stroke takes 32 ticks, or 27
 * in PAL50, a little over a second either way */
#ifdef JGR_PAL50
#define STROKE_STEP 11
#else
#define STROKE_STEP 9
#endif

void init_target_stroke(GraffitiStroke *stroke, TargetState *target)
{
    stroke->target = target;
}

void advance_target_stroke(GraffitiStroke *stroke)
{
    stroke->target->progress += STROKE_STEP;
    if (stroke->target->progress >= STROKE_COMPLETE) {
        ++stroke->target->stroke;
        stroke->target->progress = 0;
        stroke->target->completed = 1;
        delete_task(&stroke->task);
    }
}

void init_group_stroke(GraffitiStroke *stroke, TargetState *target)
{
    stroke->target = target;
    stroke->target->stroke = 0;
}

void advance_group_stroke(GraffitiStroke *stroke)
{
    Player *player;
    stroke->target->progress += STROKE_STEP;
    if (stroke->target->progress >= STROKE_COMPLETE) {
        ++stroke->target->stroke;
        stroke->target->progress = 0;
        stroke->target->completed = 1;
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
            check_trigger_success(player);
        }
        delete_task(&stroke->task);
    }
    refresh_target_paint(stroke->target);
}

void advance_group_stroke_alt(GraffitiStroke *stroke)
{
    stroke->target->progress += STROKE_STEP;
    if (stroke->target->progress >= STROKE_COMPLETE) {
        ++stroke->target->stroke;
        stroke->target->progress = 0;
        stroke->target->completed = 1;
        delete_task(&stroke->task);
        set_stage_failure_request(1);
    }
    refresh_target_paint(stroke->target);
}
