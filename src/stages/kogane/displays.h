#ifndef JGR_STAGE2_DISPLAYS_H
#define JGR_STAGE2_DISPLAYS_H

#include "task/task.h"
#include "stages/stage_time.h"

/* each camera area's display task, or null, kept in the stage task's
 * buffer */
typedef Task *Stage2Displays[CAMERA_AREA_MAX];

/* do nothing */
void init_stage2_displays(Task *stage);
/* delete every area's display */
void delete_stage2_displays(Task *stage);
/* null every area's slot without deleting its display */
void clear_stage2_displays(Task *stage);

/* spawn area's display unless its slot holds one. only areas 0, 1 and 3
 * have displays */
void spawn_stage2_display(Task *stage, int area);

/* entering cell may spawn the display of area 0 or 1, or remove every
 * display. old is ignored */
void change_stage2_display_cell(Task *stage, int cell, int old);

#endif
