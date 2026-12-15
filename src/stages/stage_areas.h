#ifndef JGR_STAGE_AREAS_H
#define JGR_STAGE_AREAS_H

#include "task/task.h"

/* each init starts area's enemies and its spray can, health and graffiti
 * pickups. each switch starts those of one area and stops the other
 * areas'. Shibuya's switch takes the quad crossed and the direction it
 * was crossed in */
void init_stage1_areas(Task *task, int area);
void stop_stage1_areas(Task *task);
void clear_stage1_areas(Task *task);
void update_stage1_areas(Task *task);
void switch_stage1_area(Task *task, unsigned quad, unsigned result);

/* Kogane's switch takes the cell entered and the cell left */
void init_stage2_areas(Task *task, int area);
void stop_stage2_areas(Task *task);
void clear_stage2_areas(Task *task);
void update_stage2_areas(Task *task);
void switch_stage2_area(Task *task, int cell, int old);

/* Benten's takes the quad crossed and its direction */
void init_stage3_areas(Task *task, int area);
void stop_stage3_areas(Task *task);
void clear_stage3_areas(Task *task);
void update_stage3_areas(Task *task);
void switch_stage3_area(Task *task, unsigned quad, int result);

/* Bantam Street has no switch, as all its cells are in one area */
void init_stage5_areas(Task *task, int area);
void clear_stage5_areas(Task *task);
void update_stage5_areas(Task *task);

/* Grind Square has none either */
void init_stage6_areas(Task *task, int area);
void clear_stage6_areas(Task *task);
void update_stage6_areas(Task *task);

#endif
