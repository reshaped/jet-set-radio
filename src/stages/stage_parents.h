#ifndef JGR_STAGE_PARENTS_H
#define JGR_STAGE_PARENTS_H

#include "task/task.h"

/* the updates of init_stage_group's parent tasks. each does nothing, since
 * a parent only holds children */
void update_spray_cans_parent(Task *);
void update_health_pickups_parent(Task *);
void update_graffiti_pickups_parent(Task *);
void update_targets_parent(Task *);
void update_event_enemies_parent(Task *);
void update_event_slots_parent(Task *);
void update_event_objects_parent(Task *);
void update_selection_events_parent(Task *);
void update_stage_effects_parent(Task *);
void update_event_models_parent(Task *);
void update_cell_objects_parent(Task *);
void update_stage_displays_parent(Task *);

#endif
