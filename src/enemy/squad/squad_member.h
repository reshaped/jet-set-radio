#ifndef JGR_SQUAD_MEMBER_H
#define JGR_SQUAD_MEMBER_H

#include "enemy/waypoint.h"
#include "enemy/squad/squad_action.h"
#include "collision/bodies.h"
#include "stages/stage_targets.h"

/* SquadGroup.state, which indexes squad_group_states. before a new state's
 * first tick, update_squad_group zeroes phase and ticks */
enum SquadRouteState {
    FORMATION_START,
    FORMATION_WAIT,
    FORMATION_APPROACH,
    FORMATION_SELECT_ACTION,
    FORMATION_FOLLOW_ROUTE,
    FORMATION_FOLLOW_FLAGGED_ROUTE,
    FORMATION_FOLLOW_TIMED_ROUTE,
    FORMATION_TURNAROUND,
    FORMATION_ADJUST_HEIGHT,
    FORMATION_SIGNAL_CHAIN,
    FORMATION_SIGNAL_MODE,
    FORMATION_TRACK_TARGET,
    FORMATION_LEAVE,
    FORMATION_BRAKE_AND_RESUME
};

enum SquadStance {
    STANCE_START,
    STANCE_WAIT,
    STANCE_POLL,
    STANCE_AIM,
    STANCE_TURN,
    STANCE_RESET,
    STANCE_WAIT_FOR_RESET,
    STANCE_STOP,
    STANCE_ENTER_TURN,
    STANCE_WAIT_FOR_TURN,
    STANCE_EXIT_TURN,
    STANCE_WAIT_FOR_IDLE,
    STANCE_LOWER,
    STANCE_WAIT_FOR_LOWER,
    STANCE_RAISE,
    STANCE_WAIT_FOR_RAISE
};

enum SquadOverlay {
    OVERLAY_SELECT,
    OVERLAY_WAIT_FOR_CLEAR,
    OVERLAY_START_BASE,
    OVERLAY_RUN_BASE,
    OVERLAY_FINISH_BASE,
    OVERLAY_START_LAYER,
    OVERLAY_RUN_LAYER,
    OVERLAY_FINISH_LAYER
};

enum SquadAnimation {
    STANCE_ANIM_READY,
    STANCE_ANIM_IDLE,
    STANCE_ANIM_IDLE_OVERLAY,
    STANCE_ANIM_TURN_EXIT,
    STANCE_ANIM_TURN_ENTER,
    STANCE_ANIM_RAISE,
    STANCE_ANIM_LOWER,
    STANCE_ANIM_RESET,
    STANCE_ANIM_STOP,
    STANCE_ANIM_AIM,
    STANCE_ANIM_TURN_A,
    STANCE_ANIM_TURN_B,
    STANCE_ANIM_TURN_HOLD,
    STANCE_ANIM_NO_OVERLAY,
    STANCE_ANIM_BASE_START,
    STANCE_ANIM_BASE_LOOP,
    STANCE_ANIM_BASE_FINISH,
    STANCE_ANIM_LAYER_START,
    STANCE_ANIM_LAYER_LOOP,
    STANCE_ANIM_LAYER_FINISH
};

/* flags of the squad's EnemyTask. FORMATION_CULLED marks a member's
 * ChainPoint instead, and FORMATION_SIGNAL marks either */
#define FORMATION_LOWERED 0x10000
#define FORMATION_RAISED 0x20000
#define FORMATION_MODE_CHANGE 0x100000
#define FORMATION_CULLED 0x200000
#define FORMATION_ALLOW_ATTACK 0x400000
#define FORMATION_SIGNAL 0x800000
#define FORMATION_PLAYER_IN_RANGE 0x2000000

/* a squad sets off at SQUAD_LOWERED_SPEED, 30 km/h, once it is lowered */
#define SQUAD_LOWERED_SPEED (2.77777791F * MOTION_STEP)

/* flags of a member's ChainPoint */
#define STANCE_LOWER_REQUEST 0x10000
#define STANCE_RAISE_REQUEST 0x20000
#define STANCE_RESET_REQUEST 0x40000
#define STANCE_TURN_REQUEST 0x80000
#define STANCE_DRAW_TARGET 0x4000000

typedef struct {
    Task task;
    EnemyTask *owner;
    unsigned short state, previous_state, resume_state, phase;
    unsigned ticks;
    struct SquadMovement *movement;
    int previous_waypoint, waypoint, reserved_waypoint;
    float braking_distance;
    unsigned braking_ticks;
    int reserved_braking[5], route_step, previous_route_step, player_ahead;
    Vec3 ground;
    int target_yaw;
    TargetState *target;
    /* the number of waypoints in data. squad_group_start reads the first two.
     * the waypoint searches loop until they find one without
     * WAYPOINT_SPECIAL, so data needs one */
    unsigned count;
    EnemyWaypoint *data;
    Segment *segment;
    Hit *hits;
    int reserved;
} SquadGroup;

typedef struct {
    Task task;
    ChainPoint point;
    Vec3 next_position;
    int reserved, action_timer, reserved_timer;
    Vec3 direction;
    Angles target_rotation;
    int previous_yaw;
    float previous_speed;
    int aim_blocked, shot, repeats, reserved_repeats;
    unsigned char state, animation_started, animation, previous_animation;
    unsigned char substate, overlay, previous_overlay, overlay_started;
    TextureList *texture;
    Model *model, *far_model, *part_model, *unused_model, *effect_model,
        *shadow;
    Motion *motion, *unused_motion, *overlay_motion, *pose, *previous_pose;
    Motion *effect_motion, *part_motion, *additive_motion;
    float frame, unused_frame, overlay_frame, effect_frame, part_frame,
        additive_frame;
    int reserved_frames[2];
    float blend;
    int reserved_blend[2];
    /* init_squad_member creates segment, but nothing registers it, so hits
     * stays null */
    Segment *segment;
    Hit *hits;
    CollisionBody *body, *alt_body;
    Hit *body_hits;
    SquadGroup *group;
    SquadActionTask *controller;
    struct SoundEffect *sound;
} SquadMember;

/* speeds and steps are per tick. leave_delay, stance_delay, follow_ticks
 * and completed_hold count ticks. completed_hold is how long a squad stays
 * at its stage target once that target completes. near_range, middle_range
 * and far_range are set_enemy_detail_fade's camera depths */
typedef struct SquadMovement {
    float acceleration, deceleration;
    float near_range, middle_range, far_range, arrival_distance;
    int turn_step;
    unsigned leave_delay, stance_delay, follow_ticks;
    float speed_threshold, approach_speed, vertical_step, range;
    float catch_up_speed, snap_distance;
    int completed_hold;
} SquadMovement;

typedef void (*SquadState)(SquadMember *);

#define SQUAD_POINT(g, index, field, type)                                     \
    WAYPOINT_FIELD((g)->data, index, field, type)
#define SQUAD_WAYPOINT_FLOAT(g, field)                                         \
    SQUAD_POINT(g, (g)->waypoint, field, float)
#define SQUAD_WAYPOINT_SPEED(g) SQUAD_WAYPOINT_FLOAT(g, speed)

/* return whether the skater is within movement->range of the squad. it sets
 * FORMATION_PLAYER_IN_RANGE to match */
int squad_player_in_range(Task *task);
/* return whether the skater's velocity doesn't oppose the squad's heading.
 * it sets player_ahead to whether the skater lies ahead of the squad. for a
 * skater at the origin it returns 1 and leaves player_ahead as it was */
int squad_player_moving_forward(Task *task);
/* return 1, without turning, when distance is under arrival_distance.
 * otherwise it turns the squad toward delta by at most turn_step and
 * returns 0 */
int aim_squad_route(Task *task, Vec3 *delta, float distance);
/* return 0 if the squad already holds mode, FORMATION_LOWERED or
 * FORMATION_RAISED. otherwise swap the squad's mode and return 1.
 * FORMATION_BRAKE_AND_RESUME then brakes the squad and changes its members'
 * stance before it resumes the calling state */
int request_squad_mode(Task *task, unsigned mode);
/* move the squad a tick along its heading, at a speed eased toward the
 * waypoint's. a squad outside arrival_distance of owner->target first turns
 * toward it by at most turn_step. it returns whether the squad was within
 * arrival_distance before the move */
int advance_squad_route(Task *task);
/* set route_step to 1 or -1, the shorter way from previous_waypoint to the
 * waypoint nearest the skater. each waypoint's distance is the leg from it to
 * the next. the old route_step goes to previous_route_step */
/* @bug when previous_waypoint is the nearest, route_step keeps its value, 0 if
 * no earlier call set it. the port sets route_step toward whichever neighbor
 * is nearer the skater */
void choose_squad_direction(Task *task);
/* step waypoint along the route, point owner->target at it and recompute the
 * braking. unless the squad holds FORMATION_SIGNAL or follows a timed route,
 * choose_squad_direction first sets route_step. the waypoint left behind can
 * then set or clear FORMATION_SIGNAL and FORMATION_ALLOW_ATTACK */
void choose_squad_waypoint(Task *task);
void move_squad_forward(Task *task);
/* set the squad's speed to approach_speed. return 1, and leave y, if y is
 * within snap_distance of height. otherwise move y toward height by at most
 * that speed and return 0 */
int move_squad_to_height(Task *task, float height);
/* while the squad moves, check_squad_ground registers a segment from its
 * position to ground. the next tick, read_squad_ground makes the segment's
 * first hit the new ground. it sets ENEMY_AIRBORNE if there was none */
void read_squad_ground(Task *task);
void check_squad_ground(Task *task);
void calculate_squad_braking(Task *task);
/* turn the squad's yaw toward owner->target by at most turn_step. it returns
 * whether the yaw points at the target after the turn */
int face_squad_route(Task *task);

/* setup_rocket_squad creates these tasks with IDs from allocate_effect_id.
 * each destroy callback frees what its init created, and the task's ID */
void init_squad_group(Task *task);
void update_squad_group(Task *task);
void destroy_squad_group(Task *task);
void init_squad_member(Task *task, void *arg);
void update_squad_member(Task *task);
void destroy_squad_member(Task *task);
void draw_squad_member(Task *task);

/* turn member's yaw toward point, in world space, by at most turn_step. it
 * zeroes pitch and roll and copies the rotation to target_rotation */
void aim_squad_member(SquadMember *member, Vec3 *point);
/* turn member's yaw, and target_rotation.y with it, toward the squad's by at
 * most turn_step. it returns whether the two yaws are equal after the turn */
int turn_squad_member(SquadMember *member);
void begin_squad_action(SquadMember *member);
void advance_member_action(SquadMember *member);

/* squad_animations' entries. a base action's clips play in motion, in the
 * stance's place. a layer action's clips play in overlay_motion, over the
 * stance */
void squad_motion_ready(SquadMember *);
void squad_motion_idle(SquadMember *);
void squad_motion_idle_overlay(SquadMember *);
void squad_motion_turn_exit(SquadMember *);
void squad_motion_turn_enter(SquadMember *);
void squad_motion_raise(SquadMember *);
void squad_motion_lower(SquadMember *);
void squad_motion_reset(SquadMember *);
void squad_motion_stop(SquadMember *);
void squad_motion_aim(SquadMember *);
void squad_motion_turn_a(SquadMember *);
void squad_motion_turn_b(SquadMember *);
void squad_motion_turn_hold(SquadMember *);
void squad_motion_base_overlay_start(SquadMember *);
void squad_motion_base_overlay_loop(SquadMember *);
void squad_motion_base_overlay_finish(SquadMember *);
void squad_motion_layer_overlay_start(SquadMember *);
void squad_motion_layer_overlay_loop(SquadMember *);
void squad_motion_layer_overlay_finish(SquadMember *);

/* squad_states, indexed by SquadMember.state. the squad drives each member's
 * stance with request flags on its ChainPoint. each STANCE_WAIT_FOR_* state
 * holds until animation moves off its clip. the clip's squad_animations entry
 * moves it off when the clip ends */
void squad_member_start(SquadMember *);
void squad_member_wait_for_activation(SquadMember *);
void squad_member_poll_flags(SquadMember *);
void squad_member_aim(SquadMember *);
void squad_member_turn(SquadMember *);
void squad_member_reset(SquadMember *);
void squad_member_wait_for_reset(SquadMember *);
void squad_member_stop(SquadMember *);
void squad_member_enter_turn(SquadMember *);
void squad_member_wait_for_turn(SquadMember *);
void squad_member_exit_turn(SquadMember *);
void squad_member_wait_for_idle(SquadMember *);
void squad_member_lower(SquadMember *);
void squad_member_wait_for_lower(SquadMember *);
void squad_member_raise(SquadMember *);
void squad_member_wait_for_raise(SquadMember *);

/* squad_substates, indexed by SquadMember.substate. on ENEMY_ATTACK_REQUEST,
 * a member starts a base action from STANCE_ANIM_AIM and a layer action from
 * STANCE_ANIM_IDLE. a member with FORMATION_SIGNAL starts neither until the
 * squad's FORMATION_SIGNAL clears */
void squad_member_select_overlay(SquadMember *);
void squad_member_wait_for_clear(SquadMember *);
void squad_member_start_base_action(SquadMember *);
void squad_member_run_base_action(SquadMember *);
void squad_member_finish_base_action(SquadMember *);
void squad_member_start_layer_action(SquadMember *);
void squad_member_run_layer_action(SquadMember *);
void squad_member_finish_layer_action(SquadMember *);

/* indexed by SquadMember.animation and by SquadMember.overlay. the entry for
 * STANCE_ANIM_NO_OVERLAY is null and never runs */
extern SquadState squad_animations[];
extern JointPoints *squad_joint_points;
extern TaskCallback squad_group_states[];
extern BoundingSphere squad_member_bounds;
extern Vec3 *squad_formations[5];
extern SquadMovement squad_movement, squad_alt_movement;
extern EnemyActionTiming squad_action, squad_alt_action;
extern SquadState squad_states[], squad_substates[];

/* move member to the next_position that move_squad_member last set. in
 * STANCE_POLL it also rolls member into its turns */
void step_squad_member(SquadMember *member);
void move_squad_member(SquadMember *member);
void animate_squad_member(SquadMember *member);
void register_squad_member(SquadMember *member);

#endif
