#ifndef JGR_NPC_ROUTES_H
#define JGR_NPC_ROUTES_H

#include "task/task.h"
#include "draw/material.h"
#include "motion/vec3.h"

enum { NPC_CELL_CAPACITY = 128 };

typedef struct {
    Task task;
    Task *cells[NPC_CELL_CAPACITY];
} NpcCellTasks;

/* create a group task under parent. under the group, create an NPC task for
 * each RoutePlacement from entry to the table's end. in the original it never
 * returns unless entry lies in the megabyte that holds MISSION_SET_BUFFER.
 * stage_group() picks the NPCs' TaskInit, and must not be STAGE_FINAL or
 * STAGE_EXTRA, which have none. the placements and their points must outlive
 * the group. it empties npc_slots and returns the group */
Task *create_npc_group(Task *parent, void *entry);

/* npc_route_settings. a walking NPC takes its next point once within
 * waypoint_distance of it in x and z. near_distance, far_distance and
 * fade_distance are camera depths for npc_near, npc_far and npc_fade. unless
 * the camera's angle is VIEW_CHASE_FOV, draw_npc_group scales them by
 * fov_scale and by VIEW_CHASE_FOV over that angle. nothing reads speed */
typedef struct {
    float speed, waypoint_distance;
    float near_distance, far_distance, fade_distance, fov_scale;
} RouteSettings;

/* an entry of npc_route_models, by RoutePlacement.model. its sounds are
 * play_npc_sound's. action_sound plays as a dodge or a flight starts.
 * a positive repeat_sound replaces the motion's, with its repeat_interval */
typedef struct {
    short repeat_sound, action_sound;
    unsigned repeat_interval;
} RouteModel;

/* an entry of npc_route_motions, by RoutePlacement.motion. speed is a walking
 * speed, per tick. a route NPC walking or idling between camera depths 0 and
 * 100 counts its ticks there. every repeat_interval + 1 of them, it plays
 * repeat_sound unless its last sound still plays */
typedef struct {
    float speed;
    short repeat_sound;
    unsigned short repeat_interval;
} RouteMotion;

typedef struct {
    Vec3 center;
    int reserved;
} RouteOffset;

extern RouteSettings npc_route_settings;
extern RouteModel npc_route_models[];
extern RouteMotion npc_route_motions[];
/* materials of all zeros. a draw copies one and gives the copy a negative
 * alpha. NJD_CONTROL_3D_OFFSET_MATERIAL then adds the copy to each diffuse
 * material drawn, so only alpha falls. npc_route_shadow is for the shadow
 * under a route NPC */
extern NinjaMaterial npc_route_shadow, npc_route_fade, npc_alt_route_fade;

/* the center of the sphere npc_visibility tests, in the NPC's own space,
 * whose origin is at its feet */
extern RouteOffset npc_visibility_offset;
/* update_npc and update_alt_npc call the entry RouteNpc.state indexes,
 * unchecked. npc_alt_route_states has no NPC_WALK, NPC_IDLE_ONCE, NPC_RISE or
 * NPC_FALLEN, so an alternate NPC must stand at a single point */
extern TaskCallback npc_route_states[9], npc_alt_route_states[9];

void npc_init_state(Task *);
void npc_wait_spawn(Task *);
void npc_walk_route(Task *);
void npc_idle_loop(Task *);
void npc_idle_once(Task *);
void npc_start_dodge(Task *);
void npc_dodge_slide(Task *);
void npc_recover_rise(Task *);
void npc_fallen_loop(Task *);
void npc_start_flee(Task *);
void npc_flee_fly(Task *);

#endif
