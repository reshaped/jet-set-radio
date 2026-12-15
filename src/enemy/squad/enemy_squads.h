#ifndef JGR_ENEMY_SQUADS_H
#define JGR_ENEMY_SQUADS_H

#include "enemy/enemy_movement.h"

/* a squad of n members takes row n - 1. point i of the row sets member i's
 * goal, in the squad's frame turned half a turn. update_enemy_squad sets the
 * squad's goal from the row's last point, and a squad that follows it heads
 * there */
typedef struct {
    Vec3 one[2], two[3], three[4], four[5], five[6];
} SquadOffsets;

#define SQUAD_ROWS(points)                                                     \
    {(points).one, (points).two, (points).three, (points).four, (points).five}

#define LARGE_SQUAD_OFFSETS                                                    \
    {{-8, 0, 0}, {23, 0, 6}, {-23, 0, 12}, {8, 0, 18}, {0, 0, 33}},            \
    {                                                                          \
        {0, 0, 0}, {-25, 0, 7}, {25, 0, 7}, {-14, 0, 18}, {14, 0, 18},         \
            {0, 0, 33}                                                         \
    }

#define CLOSE_SQUAD_OFFSETS                                                    \
    {{{0, 0, 0}, {0, 0, 7}},                                                   \
     {{9, 0, 0}, {-9, 0, 0}, {0, 0, 7}},                                       \
     {{0, 0, 0}, {9, 0, 3}, {-9, 0, 3}, {0, 0, 8}},                            \
     LARGE_SQUAD_OFFSETS}

/* a member runs actions[state], numbered by enum MemberAction, and
 * animations[animation], numbered by enum MemberAnimation. COMMON_ACTIONS
 * holds the actions from MEMBER_DECELERATE to MEMBER_HIT_REVERSE */
#define COMMON_ACTIONS                                                         \
    member_action_decelerate, member_action_slide_forward_a,                   \
        member_action_slide_forward_b, member_action_recover_forward,          \
        member_action_slide_reverse_a, member_action_slide_reverse_b,          \
        member_action_recover_reverse, hold_player_grab,                       \
        member_action_hit_forward, member_action_hit_reverse

/* COMMON_MOTIONS holds the animations from MEMBER_ANIM_SLIDE_FORWARD_A to
 * MEMBER_ANIM_HIT_REVERSE */
#define COMMON_MOTIONS                                                         \
    member_motion_slide_forward_a, member_motion_slide_forward_b,              \
        member_motion_recover_forward, member_motion_slide_reverse_a,          \
        member_motion_slide_reverse_b, member_motion_recover_reverse,          \
        member_motion_enter_action, member_motion_loop_selected_action,        \
        member_motion_hit_forward, member_motion_hit_reverse

/* SQUAD_ACTIONS_8_TO_18 holds the actions from MEMBER_APPROACH to
 * MEMBER_HIT_REVERSE. a kind that replaces only actions before
 * MEMBER_APPROACH lists its own, then these */
#define SQUAD_ACTIONS_8_TO_18 member_action_approach, COMMON_ACTIONS

/* SQUAD_ACTIONS and SQUAD_MOTION_STEPS are the common foot squad's whole
 * tables */
#define SQUAD_ACTIONS                                                          \
    member_action_start, member_action_wait, member_action_wake,               \
        member_action_move, squad_jump_start, squad_jump_air,                  \
        member_action_fall, member_action_release_grab, SQUAD_ACTIONS_8_TO_18

#define SQUAD_MOTION_STEPS                                                     \
    member_motion_idle, member_motion_stride, member_motion_slow,              \
        member_motion_stop, member_motion_jump, member_motion_start_grab,      \
        member_motion_hold_grab, member_motion_release_grab,                   \
        member_motion_wait, member_motion_wake, COMMON_MOTIONS

/* enemy_squad_states, indexed by SquadTask.state from SQUAD_START */
void squad_state_start(Task *);
void squad_state_wait(Task *);
void squad_state_delay(Task *);
void squad_state_plan(Task *);
void squad_state_follow(Task *);
void squad_state_approach(Task *);
void squad_state_return(Task *);
void squad_state_attack(Task *);
void squad_state_recover(Task *);
void squad_state_pause(Task *);
void squad_state_stop(Task *);
void squad_state_leave(Task *);
void squad_state_signal(Task *);

/* squad_attack_states, indexed by enum AttackState.
 * squad_attack_wait_for_turn drops a squad's request while another squad of
 * its type holds one */
void squad_attack_prepare(Task *);
void squad_attack_wait_for_turn(Task *);
void squad_attack_dispatch(Task *);
void squad_attack_wait_for_members(Task *);
void squad_attack_wait_for_clear(Task *);

/* squad_cycle_states, indexed by enum CycleState */
void squad_cycle_start(Task *);
void squad_cycle_wait(Task *);
void squad_cycle_trigger(Task *);
void squad_cycle_repeat(Task *);

/* squad_relay_states, indexed by enum RelayState */
void squad_relay_start(Task *);
void squad_relay_wait(Task *);
void squad_relay_delay(Task *);
void squad_relay_trigger(Task *);
void squad_relay_finish(Task *);

/* squad_action_states, indexed by enum SquadActionState */
void squad_action_start(Task *);
void squad_action_wait(Task *);
void squad_action_trigger(Task *);
void squad_action_repeat(Task *);

/* squad_group_states, indexed by enum SquadRouteState */
void squad_group_start(Task *);
void squad_group_wait_for_path(Task *);
void squad_group_approach_waypoint(Task *);
void squad_group_select_action(Task *);
void squad_group_follow_route(Task *);
void squad_group_follow_flagged_route(Task *);
void squad_group_follow_timed_route(Task *);
void squad_group_turnaround(Task *);
void squad_group_adjust_height(Task *);
void squad_group_signal_chain(Task *);
void squad_group_signal_mode(Task *);
void squad_group_track_target(Task *);
void squad_group_leave_vertical(Task *);
void squad_group_brake_and_resume(Task *);

/* riot_police_wide_actions puts these in the jump's place, at
 * RIOT_BEGIN_EFFECT and RIOT_UPDATE_EFFECT */
void riot_police_member_begin_effect(Task *);
void riot_police_member_update_effect(Task *);

/* riot_police_motion_steps puts these past SQUAD_MOTION_STEPS, at
 * RIOT_ANIM_ENTER, RIOT_ANIM_ACTIVE and RIOT_ANIM_RECOVER */
void riot_police_member_motion_enter(Task *);
void riot_police_member_motion_active(Task *);
void riot_police_member_motion_recover(Task *);

/* member_effect_states, indexed by enum MemberEffectState */
void start_member_effect_targeting(Task *);
void member_effect_arc(Task *);
void member_effect_start(Task *);
void member_effect_advance(Task *);
void member_effect_finish(Task *);

extern TaskCallback squad_cycle_states[], squad_relay_states[],
    squad_action_states[];

extern TaskCallback enemy_squad_states[];
extern TaskCallback squad_attack_states[];
/* return where the skater will be in *timing->movement_interval ticks, at
 * constant velocity and acceleration. task is an EnemyAttack. the skater's
 * current position and those in previous and older give both */
Vec3 predict_squad_target(Task *);

#endif
