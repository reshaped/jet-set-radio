#ifndef JGR_ENEMY_MOVEMENT_H
#define JGR_ENEMY_MOVEMENT_H

#include "collision/body_model.h"

/* a foot squad member's tables for a grab. its grab slot indexes them: slot 0
 * reads entry 0, and slots 1 and 2 entry 1. the action offset is where the
 * member steps as it takes the slot, in its own frame. the turn offset is its
 * step as it gives the slot up */
extern Vec3 enemy_turn_offsets[], enemy_action_offsets[];

/* a segment hit above a grabbing member's action offset sets its pitch. the
 * pitch is the angle of the hit's height over this run, negated. indexed as
 * the offsets are */
extern float enemy_action_ranges[];
/* only entry 0 is read. it turns the step a member takes out of grab slot 0 */
extern int enemy_turn_angles[];
extern BoundingSphere enemy_bounds;
extern CollisionModel enemy_capsule_model, enemy_alt_capsule_model;
extern CollisionModel enemy_sphere_model, enemy_panel_model;

/* a CollisionModel of one shape, unmoved and unscaled. id is the part a
 * contact with it reports */
#define BODY_MODEL(kind, id, shape)                                            \
    {kind, id, shape, 0, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 0, 0}

/* timeout, interval and delay count ticks. the speeds and their steps are
 * distance a tick, as KMH gives it. angle_limit and angle_step are the most
 * an angle turns in a tick, in 1/65536 turns */
typedef struct {
    unsigned timeout, wait_ticks, move_ticks;
    float speed, max_speed, speed_change, acceleration, deceleration;
    float distance, margin, spacing, offset;
    float min_step, max_step;
    float near_range, middle_range, far_range;
    float speed_step, top_speed, reach;
    unsigned interval;
    int angle_limit, angle_step;
    unsigned delay;
} EnemyMovement;

/* what a squad's attack task reads. once the squad requests an attack, the
 * task asks its first able member after first_wait ticks. it asks each next
 * after interval ticks, or after one tick with SQUAD_HEAD_ON. it withdraws
 * any request still standing wait_ticks ticks after its last ask */
typedef struct {
    unsigned interval, wait_ticks, first_wait;
    float range; /* the task stops asking once enemy->distance passes it */
    /* points at the interval of the squad's EnemyMovement */
    unsigned *movement_interval;
} EnemyTiming;

/* the states of a foot squad member, in MemberAction's order. SQUAD_ACTIONS
 * lists them for a state table */
void member_action_start(Task *);
void member_action_wait(Task *);
void member_action_wake(Task *);
void member_action_move(Task *);
void squad_jump_start(Task *);
void squad_jump_air(Task *);
void member_action_fall(Task *);
void member_action_release_grab(Task *);
void member_action_approach(Task *);
void member_action_decelerate(Task *);
void member_action_slide_forward_a(Task *);
void member_action_slide_forward_b(Task *);
void member_action_recover_forward(Task *);
void member_action_slide_reverse_a(Task *);
void member_action_slide_reverse_b(Task *);
void member_action_recover_reverse(Task *);
void hold_player_grab(Task *);
void member_action_hit_forward(Task *);
void member_action_hit_reverse(Task *);

/* a member's animation steps, in MemberAnimation's order. SQUAD_MOTION_STEPS
 * lists them */
void member_motion_idle(Task *);
void member_motion_stride(Task *);
void member_motion_slow(Task *);
void member_motion_stop(Task *);
void member_motion_jump(Task *);
void member_motion_start_grab(Task *);
void member_motion_hold_grab(Task *);
void member_motion_release_grab(Task *);
void member_motion_wait(Task *);
void member_motion_wake(Task *);
void member_motion_slide_forward_a(Task *);
void member_motion_slide_forward_b(Task *);
void member_motion_recover_forward(Task *);
void member_motion_slide_reverse_a(Task *);
void member_motion_slide_reverse_b(Task *);
void member_motion_recover_reverse(Task *);
void member_motion_enter_action(Task *);
void member_motion_loop_selected_action(Task *);
void member_motion_hit_forward(Task *);
void member_motion_hit_reverse(Task *);

/* a dog's animation steps: the entries of pack_motions, in its order */
void pack_motion_idle(Task *);
void pack_motion_move(Task *);
void pack_motion_stride_step(Task *);
void pack_motion_takeoff(Task *);
void pack_motion_land(Task *);
void pack_motion_wait(Task *);
void pack_motion_wake(Task *);
void pack_motion_begin_action(Task *);
void pack_motion_select_action(Task *);
void pack_motion_action_land(Task *);
void pack_motion_action_end(Task *);
void pack_motion_airborne(Task *);

/* a dog's own states, in the order pack_actions has them. no other state
 * table has one */
void pack_member_start(Task *);
void pack_member_wait(Task *);
void pack_member_airborne(Task *);
void pack_member_jump_a(Task *);
void pack_member_jump_b(Task *);
void pack_member_begin_jump(Task *);
void pack_member_launch(Task *);
void pack_member_resume(Task *);

/* setup_police and init_police read these, and no other squad does */
extern Vec3 *police_formations[];
extern EnemyMovement police_movement;
extern EnemyTiming police_timing;
extern TaskCallback police_actions[], police_motion_steps[];

/* a member's three ground probes, in its model space. update_enemy_member
 * carries them into the member's probe_position */
extern Vec3 member_hold_grab_points[3];
extern JointPoints *enemy_joint_targets;

#endif
