#include "graffiti/graffiti_strokes.h"

enum { TASK_STROKE_FIRST = 473, TASK_STROKE_LAST = 523 };

#ifdef NONMATCHING
static void advance_target_stroke_cb(Task *task)
{
    advance_target_stroke((GraffitiStroke *)task);
}

static void init_target_stroke_cb(Task *task, void *arg)
{
    init_target_stroke((GraffitiStroke *)task, (TargetState *)arg);
}

static void advance_group_stroke_cb(Task *task)
{
    advance_group_stroke((GraffitiStroke *)task);
}

static void advance_group_stroke_alt_cb(Task *task)
{
    advance_group_stroke_alt((GraffitiStroke *)task);
}

static void init_group_stroke_cb(Task *task, void *arg)
{
    init_group_stroke((GraffitiStroke *)task, (TargetState *)arg);
}
#endif

static inline void create_stroke(TargetState *target, TaskCallback update,
                                 TaskInit init)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent) {
        int id = find_free_task_id(TASK_STROKE_FIRST, TASK_STROKE_LAST);
        if (id >= 0) {
            create_task_with_arg(parent, update, 0, init, 0,
                                 sizeof(GraffitiStroke), id, target, 0);
        }
    }
}

void start_target_stroke(Player *player, TargetState *target)
{
#ifdef NONMATCHING
    create_stroke(target, advance_target_stroke_cb, init_target_stroke_cb);
#else
    create_stroke(target, (TaskCallback)advance_target_stroke,
                  (TaskInit)init_target_stroke);
#endif
}

void start_group_stroke(Player *player, TargetState *target)
{
#ifdef NONMATCHING
    create_stroke(target, advance_group_stroke_cb, init_group_stroke_cb);
#else
    create_stroke(target, (TaskCallback)advance_group_stroke,
                  (TaskInit)init_group_stroke);
#endif
}

void start_group_stroke_alt(Player *player, TargetState *target)
{
#ifdef NONMATCHING
    create_stroke(target, advance_group_stroke_alt_cb, init_group_stroke_cb);
#else
    create_stroke(target, (TaskCallback)advance_group_stroke_alt,
                  (TaskInit)init_group_stroke);
#endif
}
