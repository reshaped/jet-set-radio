#ifndef JGR_ATTRACT_SWITCH_H
#define JGR_ATTRACT_SWITCH_H

#include "task/task.h"

/* Shibuya's stage task loads and releases its area textures through these.
 * task is the parent of each loader. end_stage1_area_switch and
 * stage1_area_quad_callback do nothing */
void init_stage1_area_switch(Task *task);
/* choose a load by the cell of area 0 that holds the stage reference point.
 * it chooses once each time that cell changes, and only cells 1, 2 and 3
 * choose one */
void update_stage1_area_switch(Task *task);
void end_stage1_area_switch(Task *task);
/* the stage's cell callback. old is the global cell left, and cell the one
 * entered */
void switch_stage1_cell_textures(Task *task, int cell, int old);
void stage1_area_quad_callback(Task *task, int index, int result);

/* Kogane's loads follow its cell callback alone. init_stage2_area_switch
 * and end_stage2_area_switch do nothing */
void init_stage2_area_switch(Task *task);
void end_stage2_area_switch(Task *task);
void switch_stage2_cell_textures(Task *task, int cell, int old);

#endif
