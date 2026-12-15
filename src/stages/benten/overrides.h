#ifndef JGR_STAGE3_OVERRIDES_H
#define JGR_STAGE3_OVERRIDES_H

#include "stages/models.h"
#include "stages/placements.h"

enum { STAGE3_OVERRIDE_COUNT = 6 };

/* the group 2 rows a mission can replace. bit i of a mask selects entry i */
extern CellOverride stage3_cell_overrides[STAGE3_OVERRIDE_COUNT];

/* clear every active flag without restoring a row */
void init_stage3_overrides(Task *task);
/* free the replacement rows' collision groups and put the original rows
 * back */
void remove_stage3_overrides(Task *task);
/* for each bit set in mask, put that override's replacement row in its cell.
 * then build collision groups for the rows of every active override. call it
 * once between init_stage3_overrides and remove_stage3_overrides, since a
 * second call leaks the first call's groups */
void apply_stage3_overrides(int mask);
/* put each active override's original row back and clear its active flag.
 * free_stage3_override_groups frees only active overrides' groups, so it
 * must run first */
void restore_stage3_cells(void);
void create_stage3_override_groups(void);
void free_stage3_override_groups(void);
/* register the active overrides' collision groups in task's cell_hits, by
 * cell. task must be a StageGroupTask */
void register_stage3_overrides(Task *task);

#endif
