#ifndef JGR_STAGE2_RUNTIME_H
#define JGR_STAGE2_RUNTIME_H

#include "stages/draw.h"
#include "stages/kogane/cells.h"
#include "stages/stage_cells.h"

void draw_stage2_cells(Task *task);
void init_stage2_collision(Task *task);
void free_stage2_collision(Task *task);
void register_stage2_collision(Task *task);

/* delete every cell's NPC group and its group 3 and group 6 tasks */
void delete_stage2_objects(Task *task);
/* forget each placement's task and each group 3 placement's area link
 * without deleting a task. a group 3 task's destructor writes to its
 * placement, so the placement must outlive the task */
void clear_stage2_objects(Task *task);

/* delete the objects of each cell that old sees and cell doesn't. then spawn
 * those of each cell that cell sees and old doesn't. a cell sees itself, and
 * a negative cell sees nothing */
void change_stage2_objects(Task *task, int cell, int old);

#endif
