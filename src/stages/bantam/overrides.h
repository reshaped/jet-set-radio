#ifndef JGR_STAGE5_OVERRIDES_H
#define JGR_STAGE5_OVERRIDES_H

#include "stages/placements.h"

enum { STAGE5_OVERRIDE_COUNT = 4 };

typedef struct {
    Vec3 axis;
    int reserved;
} PaddedAxis;

/* the group 2 rows a mission can replace. bit i of a mask selects entry i */
extern CellOverride stage5_cell_overrides[STAGE5_OVERRIDE_COUNT];
/* the gate's, barrier's and swing's local forward axes. each prop's update
 * turns its axis by the prop's yaw. on a hit to the body, the hitter's
 * direction along it picks the sign of scale.z. a negative scale.z mirrors the
 * prop's motion */
extern PaddedAxis stage5_gate_axis, stage5_barrier_axis,
    stage5_swing_update_axis;

/* clear every active flag without restoring a row */
void init_stage5_overrides(Task *task);
/* free the replacement rows' collision groups and put the original rows
 * back */
void remove_stage5_overrides(Task *task);
/* for each bit set in mask, put that override's replacement row in its cell.
 * then build collision groups for the rows of every active override. call it
 * once between init_stage5_overrides and remove_stage5_overrides, since a
 * second call leaks the first call's groups */
void apply_stage5_overrides(int mask);
/* register the active overrides' collision groups in task's cell_hits, by
 * cell. task must be a StageGroupTask */
void register_stage5_overrides(Task *task);

#endif
