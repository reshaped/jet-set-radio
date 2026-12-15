#ifndef JGR_ENEMY_IMPACT_H
#define JGR_ENEMY_IMPACT_H

#include "motion/vec3.h"
#include "task/task.h"
#include "draw/material.h"
#include "collision/body_model.h"

enum EnemyImpactType {
    IMPACT_COMMON,
    IMPACT_HELICOPTER,
    IMPACT_HEAVY_HELICOPTER,
    IMPACT_TANK
};

/* start an impact at a copy of position, unless the HUD root task is missing.
 * type is an EnemyImpactType, stored too late for the impact to read: see
 * init_enemy_impact */
void create_enemy_impact_effect(Vec3 *position, int type);

/* start a prop that plays stage_object_motion_c once at x, y, z, then deletes
 * itself. create_enemy_prop returns the prop, or null when no id from
 * TASK_SHARED_FIRST to TASK_SHARED_LAST is free */
Task *create_enemy_prop(Task *parent, float x, float y, float z);

#define IMPACT_SEGMENTS 9

/* the model of an impact's body */
extern CollisionModel impact_body_model;
/* both of an impact's draws are culled by this sphere */
extern BoundingSphere impact_draw_bounds;
/* offsets from an impact's position, turned by its yaw. an impact registers a
 * segment on each of its first IMPACT_SEGMENTS ticks. each runs down to an
 * offset from 20 units above it. as register_enemy_impact's @bug says, the
 * segments take entries 1 to 9, the last past the table */
extern Vec3 impact_segment_offsets[IMPACT_SEGMENTS];
/* draw_enemy_impact copies the first and draw_impact_command the second. each
 * sets its copy's alpha */
extern NinjaMaterial impact_draw_material, impact_command_material;

#endif
