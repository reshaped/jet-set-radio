#ifndef JGR_PULSE_H
#define JGR_PULSE_H

#include "task/task.h"
#include "motion/mesh.h"
#include "collision/body_model.h"

/* state indexes pulse_steps, which update_pulse runs once a tick. ticks
 * counts the ticks left in PULSE_HOLD */
typedef struct {
    Task task;
    Vec3 position;
    int ticks;
    unsigned short state, timer;
    float scale, max_scale;
    Model *model;
    CollisionBody *body;
} Pulse;

enum { PULSE_GROW, PULSE_HOLD, PULSE_SHRINK, PULSE_DONE, PULSE_STEP_COUNT };
void grow_pulse(Task *task);
void hold_pulse(Task *task);
void shrink_pulse(Task *task);
void finish_pulse(Task *task);
extern TaskCallback pulse_steps[PULSE_STEP_COUNT];
extern CollisionModel pulse_model;

/* create a pulse at position under parent, or under TASK_HUD_ROOT for a null
 * parent. return null when that task is missing. the pulse grows to
 * max_scale and holds for ticks ticks, then shrinks and deletes itself. a
 * ticks of -1 holds for 2^32 - 1 ticks in the original and forever in the
 * port. with collides, the pulse has a body of pulse_model. it registers the
 * body while it holds and the skater is within 50 units */
Task *create_pulse(Task *parent, Vec3 *position, int ticks, int collides,
                   float max_scale);

#endif
