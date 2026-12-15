#ifndef JGR_ENEMY_GROUPS_H
#define JGR_ENEMY_GROUPS_H

#include "enemy/action_timing.h"
#include "enemy/rates.h"
#include "enemy/squad/enemy_squads.h"
#include "draw/material.h"
#include "textures/texture.h"

typedef struct {
    float acceleration, deceleration, gravity;
    float near_range, far_range, waypoint_radius;
    int max_turn;
    float speed_scale;
    int turn_step;
} EnemyDrive;

#define DRIVE_SETTINGS                                                         \
    {KMH_PER_SEC(20), KMH_PER_SEC(50), 0.4F,       300.0F, 700.0F,             \
     10.0F,           0xaaa,           1.3333334F, 64}

/* fire squad animation steps. fire_squad_trail_motion creates the member's
 * trail task, and fire_squad_member_motion_finish_trail deletes it once it
 * has finished */
void fire_squad_member_motion_windup(Task *);
void fire_squad_trail_motion(Task *);
void fire_squad_member_motion_finish_trail(Task *);
void fire_squad_member_motion_loop(Task *);

/* fire squad member states. track_target aims at the skater's recorded
 * positions, and choose_target at one of fire_squad_targets */
void fire_squad_member_wait(Task *);
void fire_squad_member_wake(Task *);
void fire_squad_member_approach(Task *);
void fire_squad_member_turn(Task *);
void fire_squad_member_track_target(Task *);
void fire_squad_member_resume(Task *);
void fire_squad_member_choose_target(Task *);
void fire_squad_member_end_turn(Task *);
void fire_squad_member_recover(Task *);
void fire_squad_member_stand(Task *);

/* trail task states. extend adds a sample a tick, and retract drops one from
 * each end */
void fire_squad_member_trail_start(Task *);
void fire_squad_member_trail_extend(Task *);
void fire_squad_member_trail_retract(Task *);
void fire_squad_member_trail_finish(Task *);

/* parachutist member states. spawn_part creates the member's part task as
 * its descent starts */
void parachutist_member_start(Task *);
void parachutist_member_spawn_part(Task *);
void parachutist_member_begin_action(Task *);
void parachutist_member_track_target(Task *);
void parachutist_member_approach(Task *);
void parachutist_member_decelerate(Task *);
void parachutist_member_finish_action(Task *);

/* parachutist animation steps, in the order of ParaAnimation */
void parachutist_member_motion_start(Task *);
void parachutist_member_motion_approach(Task *);
void parachutist_member_motion_action(Task *);
void parachutist_member_motion_effect(Task *);
void parachutist_member_motion_recover(Task *);

/* the part task's states, in the order of ParaPartState. attach follows the
 * member until the member's state is PARA_DECELERATE */
void parachutist_member_part_start(Task *);
void parachutist_member_part_attach(Task *);
void parachutist_member_part_advance(Task *);
void parachutist_member_part_hold(Task *);

/* the patrol car, the sedan and the police bike. a vehicle's trail follows
 * the two points of its joint targets. each initial_ value is zero, and only
 * starts a local */
extern BoundingSphere patrol_car_bounds;
extern JointPoints *patrol_car_joint_targets;
extern Angles patrol_car_initial_point, patrol_car_initial_offset;
extern Vec3 patrol_car_initial_direction, patrol_car_initial_contact;

extern BoundingSphere sedan_bounds;
extern Angles sedan_initial_point, sedan_initial_offset;
extern Vec3 sedan_initial_direction, sedan_initial_contact;

extern Vec3 police_bike_initial_direction, police_bike_initial_contact;

extern BoundingSphere police_bike_bounds;
extern JointPoints *police_bike_joint_targets;

#endif
