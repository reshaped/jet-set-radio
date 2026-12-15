#include "task/factories.h"
#include "hud/hud_meters.h"
#include "hud/trick_display.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

typedef struct {
    Task task;
    int state;
    float x, y, z;
} TrickTotal;

/* the update moves a new total to TRICK_TOTAL_IDLE and leaves it there.
 * nothing sets TRICK_TOTAL_UNUSED */
enum { TRICK_TOTAL_INIT, TRICK_TOTAL_IDLE, TRICK_TOTAL_UNUSED };

void update_trick_total_task(Task *);
#ifdef NONMATCHING
void draw_trick_total_task(Task *);
#else
void draw_trick_total_task(TrickTotal *);
#endif
void init_trick_total_task(Task *);
void destroy_trick_total_task(Task *);

Task *create_trick_total_task(Task *parent)
{
#ifdef NONMATCHING
    return create_task(parent, update_trick_total_task, draw_trick_total_task,
                       init_trick_total_task, destroy_trick_total_task,
                       sizeof(TrickTotal), TASK_TRICK_TOTAL, 0);
#else
    return create_task(parent, update_trick_total_task,
                       (TaskCallback)draw_trick_total_task,
                       init_trick_total_task, destroy_trick_total_task,
                       sizeof(TrickTotal), TASK_TRICK_TOTAL, 0);
#endif
}

void set_trick_total_position(Task *task, float x, float y)
{
    TrickTotal *total = (TrickTotal *)task;

    total->x = x;
    total->y = y;
}

void set_trick_total_depth(Task *task, float z)
{
    TrickTotal *total = (TrickTotal *)task;

    total->z = z;
}

void init_trick_total_task(Task *task)
{
    TrickTotal *total = (TrickTotal *)task;

    total->state = TRICK_TOTAL_INIT;
    total->x = 0;
    total->y = 0;
    clear_trick_points();
}

void update_trick_total_task(Task *task)
{
    TrickTotal *total = (TrickTotal *)task;

    switch (total->state) {
    case TRICK_TOTAL_INIT:
        total->state = TRICK_TOTAL_IDLE;
        break;
    case TRICK_TOTAL_IDLE:
    case TRICK_TOTAL_UNUSED:
        break;
    }
}

#ifdef NONMATCHING
void draw_trick_total_task(Task *task)
{
    TrickTotal *total = (TrickTotal *)task;
    if (!(stage_flags() & STAGE_HIDE_TRICK_HUD)) {
        float saved_anchor = wide_anchor;
        wide_anchor = WIDE_LEFT;
        draw_trick_total(total->x, total->y, total->z, trick_point_total[0],
                         1.0F, DIGITS_TOTAL);
        wide_anchor = saved_anchor;
    }
}
#else
void draw_trick_total_task(TrickTotal *total)
{
    if (!(stage_flags() & STAGE_HIDE_TRICK_HUD)) {
        draw_trick_total(total->x, total->y, total->z, trick_point_total[0],
                         1.0F, DIGITS_TOTAL);
    }
}
#endif

void destroy_trick_total_task(Task *task)
{
    (void)task;
}
