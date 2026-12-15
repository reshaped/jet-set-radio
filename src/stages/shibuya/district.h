#ifndef JGR_STAGE1_RUNTIME_H
#define JGR_STAGE1_RUNTIME_H

#include "stages/group.h"
#include "collision/regions.h"

/* set bit i of mask to give cell stage1_split_cells[i] the group 3 row
 * stage1_split_b[i]. clear it to give stage1_split_a[i] */
void select_stage1_split_cells(unsigned mask);

void change_stage1_area(int area, int previous);
void change_stage1_cell(int cell, int old);
void stage1_quad_callback(unsigned index, int result);
void stage1_targets_complete(Task *task);
void stage1_timeout(void);
void update_stage1_regions(Task *task);
void update_stage1_sound(StageGroupTask *stage);
void register_stage1_collision(Task *task);

/* update_stage1_regions registers these while a TASK_HUD_ROOT task exists */
extern RegionList stage1_regions;
/* update_stage1_sound plays a sound at each point while a TASK_HUD_ROOT task
 * exists and attract playback is off */
extern Vec3 stage1_sound_position_a, stage1_sound_position_b;

#endif
