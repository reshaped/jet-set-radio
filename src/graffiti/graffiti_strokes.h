#ifndef JGR_GRAFFITI_STROKES_H
#define JGR_GRAFFITI_STROKES_H

#include "player/player.h"
#include "stages/stage_targets.h"

/* a target's progress runs from 0 to STROKE_COMPLETE over one stroke */
enum { STROKE_COMPLETE = 288 };

typedef struct {
    Task task;
    TargetState *target;
} GraffitiStroke;

/* create a stroke task for target under TASK_HUD_ROOT. without the HUD root or
 * a free task ID it creates nothing. the Player argument goes unread. target
 * must stay valid until the stroke ends. the task adds to target's progress
 * each tick. at STROKE_COMPLETE it counts the stroke, starts progress over,
 * marks target completed and deletes itself */
void start_target_stroke(Player *, TargetState *);
/* as start_target_stroke, but the task first sets target's stroke count to
 * 0, and repaints target each tick. at STROKE_COMPLETE it also checks the
 * skater's trigger for success */
void start_group_stroke(Player *, TargetState *);
/* as start_group_stroke, but at STROKE_COMPLETE the task requests a stage
 * failure instead of checking the trigger */
void start_group_stroke_alt(Player *, TargetState *);

/* the stroke tasks' callbacks */
void init_target_stroke(GraffitiStroke *, TargetState *);
void init_group_stroke(GraffitiStroke *, TargetState *);
void advance_target_stroke(GraffitiStroke *);
void advance_group_stroke(GraffitiStroke *);
void advance_group_stroke_alt(GraffitiStroke *);

#endif
