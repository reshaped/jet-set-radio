#ifndef JGR_TARGET_QUERIES_H
#define JGR_TARGET_QUERIES_H

#include "stages/stage_targets.h"

enum { QUERY_LIMIT = 10, CONTACT_LIMIT = 50, TARGET_LIMIT = 200 };

/* the queues behind the queries stage_targets.h declares. each count
 * indexes its parallel arrays, and target_volume_pending marks the one
 * volume query */
extern Vec3 target_query_points[QUERY_LIMIT];
extern int target_incomplete_only[QUERY_LIMIT];
extern TargetState **target_results[QUERY_LIMIT];
extern unsigned target_query_count;
extern Vec3 target_contacts[CONTACT_LIMIT];
extern unsigned target_contact_count;
extern TargetState *target_objects[TARGET_LIMIT];
extern int *target_hits[TARGET_LIMIT];
extern unsigned target_object_count;
extern Vec3 target_reference;
extern TargetState *volume_target;
extern int *target_volume_result;
extern unsigned target_volume_pending;

#endif
