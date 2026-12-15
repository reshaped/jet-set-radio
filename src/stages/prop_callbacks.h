#ifndef JGR_PROP_CALLBACKS_H
#define JGR_PROP_CALLBACKS_H

#include "task/task.h"

/* Grind Square makes lod props for some group 3 placements. one draws its
 * lod model past stage6_lod_distance_3 from the camera */
void update_lod_prop(Task *);
void draw_lod_prop_task(Task *);
void init_lod_prop(Task *, void *);
void destroy_lod_prop(Task *);

/* Benten billboards face the camera and loop the motion supplied by their
 * placement */
void update_stage3_billboard(Task *);
void draw_stage3_billboard(Task *);
void init_stage3_billboard(Task *, void *);
void destroy_stage3_billboard(Task *);

/* a Benten group 5 placement's model ID selects its model, textures and UV
 * animation */
void update_stage3_uv_prop(Task *);
void draw_stage3_uv_prop(Task *);
void init_stage3_uv_prop(Task *, void *);
void destroy_stage3_uv_prop(Task *);

/* a hit from either skater starts a barrier's motion. the hitter's
 * direction of travel decides which way it falls */
void update_stage5_barrier(Task *);
void draw_stage5_barrier(Task *);
void destroy_stage5_barrier(Task *);

/* the gate holds open until the first skater is over 100 units away. it
 * then plays its motion backward to close */
void update_stage5_gate(Task *);
void draw_stage5_gate(Task *);
void destroy_stage5_gate(Task *);

/* the swing fades at the end of its motion before the task is removed */
void update_stage5_swing(Task *);
void draw_stage5_swing(Task *);
void destroy_stage5_swing(Task *);

/* on Grind Square, culling a prop also pauses its UV animation */
void update_stage6_object(Task *);
void draw_stage6_object(Task *);
void init_stage6_object(Task *, void *);
void destroy_stage6_object(Task *);

#endif
