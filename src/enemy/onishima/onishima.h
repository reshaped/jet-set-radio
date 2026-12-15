#ifndef JGR_ONISHIMA_H
#define JGR_ONISHIMA_H

#include "enemy/enemy_resources.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_sound.h"
#include "sound/playback.h"
#include "enemy/enemy_groups.h"
#include "enemy/enemy_tracking.h"
#include "stages/stage_targets.h"

/* the most a knock, or a tick of the slide it starts, turns Onishima:
 * 5 degrees. a knock forward turns him toward direction, and a knock back turns
 * his back toward it */
enum { ONISHIMA_SLIDE_TURN = 0x38e };

enum {
    ONISHIMA_START,
    ONISHIMA_WAIT_FOR_ACTIVATION,
    ONISHIMA_PLAN_ROUTE,
    ONISHIMA_FOLLOW_ROUTE,
    ONISHIMA_APPROACH_TARGET,
    ONISHIMA_PURSUE_PLAYER,
    ONISHIMA_RETURN_TO_REGION,
    ONISHIMA_TIMED_APPROACH,
    ONISHIMA_FIRE,
    ONISHIMA_FINISH_EFFECT,
    ONISHIMA_REST,
    ONISHIMA_SELECT_WAYPOINT,
    ONISHIMA_TURN_TO_TARGET,
    ONISHIMA_WAIT_FOR_PATROL,
    ONISHIMA_PATROL,
    ONISHIMA_INTERRUPT_EFFECT,
    ONISHIMA_RESUME,
    ONISHIMA_SLIDE_FORWARD_LIGHT,
    ONISHIMA_SLIDE_FORWARD_HARD,
    ONISHIMA_RECOVER_FORWARD,
    ONISHIMA_SLIDE_REVERSE_LIGHT,
    ONISHIMA_SLIDE_REVERSE_HARD,
    ONISHIMA_RECOVER_REVERSE,
    ONISHIMA_STATE_COUNT
};

enum {
    ONISHIMA_ANIM_IDLE,
    ONISHIMA_ANIM_RUN,
    ONISHIMA_ANIM_SLOW,
    ONISHIMA_ANIM_STOP,
    ONISHIMA_ANIM_NOOP,
    ONISHIMA_ANIM_AIM,
    ONISHIMA_ANIM_FIRE,
    ONISHIMA_ANIM_LOWER,
    ONISHIMA_ANIM_ENTER_REST,
    ONISHIMA_ANIM_REST,
    ONISHIMA_ANIM_REST_OVERLAY,
    ONISHIMA_ANIM_SLIDE_FORWARD_LIGHT,
    ONISHIMA_ANIM_SLIDE_FORWARD_HARD,
    ONISHIMA_ANIM_RECOVER_FORWARD,
    ONISHIMA_ANIM_SLIDE_REVERSE_LIGHT,
    ONISHIMA_ANIM_SLIDE_REVERSE_HARD,
    ONISHIMA_ANIM_RECOVER_REVERSE,
    ONISHIMA_ANIM_HOLD,
    ONISHIMA_ANIM_COUNT
};

/* indices into onishima_motions */
enum {
    ONISHIMA_CLIP_POSE = 0,
    ONISHIMA_CLIP_TILT = 2,
    ONISHIMA_CLIP_ENTER_REST = 3,
    ONISHIMA_CLIP_RECOVER_REVERSE = 5,
    ONISHIMA_CLIP_RECOVER_FORWARD = 6,
    ONISHIMA_CLIP_FAST_STRIDE = 8,
    ONISHIMA_CLIP_SLOW = 9,
    ONISHIMA_CLIP_AIM_A = 10,
    ONISHIMA_CLIP_FIRE_A = 11,
    ONISHIMA_CLIP_LOWER_A = 12,
    ONISHIMA_CLIP_AIM_B = 13,
    ONISHIMA_CLIP_FIRE_B = 14,
    ONISHIMA_CLIP_LOWER_B = 15,
    ONISHIMA_CLIP_IDLE = 16,
    ONISHIMA_CLIP_REST_OVERLAY = 17,
    ONISHIMA_CLIP_SLIDE_REVERSE_LIGHT = 18,
    ONISHIMA_CLIP_SLIDE_REVERSE_HARD = 19,
    ONISHIMA_CLIP_SLIDE_FORWARD_LIGHT = 20,
    ONISHIMA_CLIP_SLIDE_FORWARD_HARD = 21,
    ONISHIMA_CLIP_STOP = 22,
    ONISHIMA_CLIP_STRIDE = 23
};

enum {
    ONISHIMA_RESTING = 0x10000,
    ONISHIMA_ATTACK_ACTIVE = 0x20000,
    ONISHIMA_CHASING = 0x100000,
    ONISHIMA_INTERRUPT_PENDING = 0x200000,
    ONISHIMA_TARGET_CLEARED = 0x400000
};

/* play_enemy_sound codes. the high half is the group, 0x11, and the low
 * half the sample. play_enemy_sound plays any negative code from
 * BANK_ENEMY_MIDI, and ONISHIMA_SFX_MOVE, 0xffff0006, is its sample 6 */
enum {
    ONISHIMA_SFX_CHASE_A = 0x110000,
    ONISHIMA_SFX_CHASE_B = 0x110001,
    ONISHIMA_SFX_AIM = 0x110002,
    ONISHIMA_SFX_PAUSE = 0x110003,
    ONISHIMA_SFX_KNOCKDOWN = 0x110004,
    ONISHIMA_SFX_FIRE = 0x110005,
    ONISHIMA_SFX_EMPTY = 0x110006,
    ONISHIMA_SFX_MOVE = -65530
};

enum {
    ONISHIMA_SOUND_ACTION,
    ONISHIMA_SOUND_MOVE,
    ONISHIMA_SOUND_FIRE,
    ONISHIMA_SOUND_COUNT
};

/* setup_onishima creates Onishima under owner, his EnemyTask, and keeps
 * the spawn's waypoints in points without a copy. init_onishima, which
 * create_task runs first, reads neither */
typedef struct {
    Task task;
    EnemyTask *owner;
    unsigned state, previous_state;
    int route_ticks;
    EnemyMovement *movement;
    /* next_position is the step the states propose.
     * register_onishima_collision probes the ground along it, and the next
     * tick's resolve_onishima_ground moves owner->position there */
    Vec3 next_position, previous_position;
    /* the heading the last knock or slide left, which only they write. the
     * idle step starts the run, and the run step keeps it, while
     * owner->rotation.y differs from it */
    int slide_yaw;
    /* the first ground hit's plane normal. at an obstacle, it loses its y
     * and returns to unit length */
    Vec3 normal;
    int repeats; /* live shots left. 0, -1 and -2 fire empty */
    unsigned overlay_variant; /* nonzero picks the A clips, zero the B */
    unsigned waypoint_count;
    EnemyPoint *points;
    unsigned waypoint_index;
    float brake; /* nothing reads it */
    int target_yaw, yaw_before_turn, aim_blocked;
    Vec3 direction;
    int turn_delay;
    Vec3 last_turn;
    int turn_side;
    Vec3 last_valid_position;
    Model *model;
    TextureList *textures;
    Model *shadow, *effect_model;
    TextureList *effect_texture; /* nothing reads it */
    Motion *base, *blend, *overlay, *motion, *secondary, *effect_motion;
    float frame, blend_frame, overlay_frame, effect_frame, weight, fade;
    int started, animation, previous_animation;
    float stride, stride_weight;
    Segment *segment;
    Hit *hits;
    CollisionBody *capsule, *sphere;
    Hit *body_hits;
    SoundEffect *sounds[ONISHIMA_SOUND_COUNT];
    TargetState *target;
} Onishima;

extern EnemyMovement onishima_movement;
extern EnemyActionTiming onishima_timing;
extern CollisionModel onishima_capsule_model, onishima_sphere_model;

/* draw_onishima sets the detail by this sphere's depth against
 * onishima_movement's near_range, middle_range and far_range */
extern BoundingSphere onishima_bounds;

/* both place points on joint 10. draw_onishima draws the shot effect at
 * the first of onishima_joint_targets' two, aimed away from the second.
 * onishima_joint_target's one point centers the attack sphere */
extern JointPoints *onishima_joint_targets, *onishima_joint_target;

extern TaskCallback onishima_states[ONISHIMA_STATE_COUNT];
extern TaskCallback onishima_motion_steps[ONISHIMA_ANIM_COUNT];

/* draw_onishima sets ENEMY_DEPARTED once the camera culls Onishima while
 * ENEMY_STOP_REQUEST is set */
void init_onishima(Task *);
void destroy_onishima(Task *);
void update_onishima(Task *);
void draw_onishima(Task *);

/* step next_position at owner->speed toward the path's point in xz, and
 * by owner->vertical_speed in y. the step's heading turns from
 * owner->rotation toward the point by at most movement->angle_limit, and
 * owner->rotation stays. while owner->position lies in a region,
 * last_valid_position keeps it. reaching the point, within owner->speed
 * in xz, sets owner->region to the node's index and moves owner->path on.
 * owner->speed drops to 0 if the new node is the path's end, whose index
 * is below 0. it returns 0 without a step where owner->path is already the
 * end. it also returns 0 where the new node's is_crossing is 0 and its next
 * is the end, and 1 otherwise */
int follow_onishima_path(Task *);
/* brake, turn and step next_position toward *owner->target at
 * owner->speed. it returns the xz distance to the target before the step,
 * less the speed. it returns 0 within movement->min_step of the target,
 * without a turn or a step. a step into a region sets owner->region, and
 * last_valid_position takes owner->position. where the step would end in no
 * region, it returns -1 and leaves next_position. in
 * ONISHIMA_RETURN_TO_REGION it takes any step, and sets neither */
float move_onishima_to_target(Task *);

/* move owner->position to next_position, fitted to the hits of the probe
 * register_onishima_collision made last tick. this does nothing while
 * Onishima stands still on the ground. the first hit gives next_position
 * its x and z, and normal its plane's normal. where enemy_ignores_hit_tag
 * returns 0 for some hit's tag, he lands at the first hit's height.
 * ENEMY_OBSTACLE marks any hit skipped before the one accepted, and
 * ENEMY_AIRBORNE a probe with no landing. a probe without hits leaves
 * ENEMY_OBSTACLE and normal as they were. owner->rotation turns toward the step
 * by at most movement->angle_limit. in the air, vertical_speed loses
 * movement->speed_step a tick, within 0 and -movement->top_speed, and the
 * pitch levels */
void resolve_onishima_ground(Task *);
/* raise owner->speed by movement->acceleration, up to speed. a faster
 * Onishima drops to speed at once */
void accelerate_onishima(Task *, float);
/* count owner->timer up. once it reaches movement->timeout, enter
 * ONISHIMA_REST with ONISHIMA_RESTING set. onishima_rest brakes for
 * movement->wait_ticks + 1 ticks, then returns to the state Onishima
 * left */
void rest_onishima_if_due(Task *);

/* check_onishima_hits acts on the first TASK_PLAYER hit in body_hits. it
 * ignores a skater who staggers, is knocked down or recovers, or who
 * clears or finishes the stage. onishima_hit_listed_player_part takes
 * hands, elbows, shoulders, skates and knees. onishima_hit_other_player_part
 * takes the rest, and the two respond alike. a skater ahead of Onishima and
 * closing knocks him back. one behind him and moving away knocks him
 * forward */
void check_onishima_hits(Task *);
void onishima_hit_other_player_part(Task *, PairHit *);
void onishima_hit_listed_player_part(Task *, PairHit *);
void knock_onishima_forward(Task *, PairHit *);
void knock_onishima_back(Task *, PairHit *);
int onishima_hit_direction(Task *, PairHit *);

/* while Onishima moves or falls, probe the ground from above
 * owner->position to below next_position. near the skater the capsule
 * takes motion's pose and reports into body_hits. while
 * ENEMY_ATTACK_REQUEST is set, the sphere then sits at
 * onishima_joint_target */
void register_onishima_collision(Task *);

/* animate_onishima runs onishima_motion_steps[animation], which sets base,
 * blend and overlay, and mixes them into motion. a change of animation
 * first zeroes started, frame, blend_frame and overlay_frame. it also
 * drops blend, overlay and effect_motion. previous_position then keeps
 * owner->position. a departed or hidden Onishima skips it all.
 * tilt_onishima adds the pitch, owner->rotation.x, to motion through
 * ONISHIMA_CLIP_TILT */
void animate_onishima(Task *);
void blend_onishima_stride(Task *);
void tilt_onishima(Task *);

#define ONISHIMA(t) ((Onishima *)(t))

/* place Onishima at owner->start, hidden, with points[1] as his target */
void onishima_start(Task *);
/* show Onishima once owner->position lies outside the camera's view, or
 * beyond movement->far_range of it */
void onishima_wait_for_activation(Task *);
/* follow the path to a target in another region. otherwise approach
 * owner->target, or pursue it while ONISHIMA_CHASING is set. off the map,
 * head for the center of the region holding last_valid_position. where no
 * region holds it, brake. while Onishima chases a skater in no region, he
 * only brakes */
void onishima_plan_route(Task *);
/* start the chase once poll_enemy_trigger passes. replan once route_ticks
 * passes movement->move_ticks, or once follow_onishima_path returns 0 */
void onishima_follow_route(Task *);
/* start the chase once poll_enemy_trigger passes. within movement->margin
 * of the target, select the next waypoint */
void onishima_approach_target(Task *);
/* start the attack within movement->distance of the skater. replan where
 * the skater's region isn't Onishima's */
void onishima_pursue_player(Task *);
/* once Onishima is back in a region, replan with the skater as his
 * target */
void onishima_return_to_region(Task *);

/* aim for onishima_timing.interval ticks, then fire. each tick sets
 * enemy_marker_requested */
void onishima_timed_approach(Task *);
/* wait onishima_timing.initial_ticks ticks. then fire repeat_count shots
 * and three empty ones, interval ticks apart. the gap after the second
 * shot is repeat_ticks instead. the first two shots are BEAM_GROUND.
 * before each later one, a BEAM_PROBE warning_ticks ahead sets
 * ENEMY_AIM_PENDING. the shot is BEAM_HIT while that flag holds. a
 * blocked probe, a boosting skater or a failed enemy_can_target_player
 * clears it. each tick sets enemy_marker_requested, and
 * enemy_marker_animation_requested while the aim is pending. the burst
 * ends once ENEMY_ATTACK_REQUEST clears. it also ends where the skater is
 * knocked down or in no region. it ends too once move_onishima_to_target
 * returns more than movement->distance */
void onishima_fire(Task *);
/* lower the aim, and replan three seconds later */
void onishima_finish_effect(Task *);
void onishima_rest(Task *);

/* target the next waypoint, wrapping to points[0], and stop there. the
 * stay is seven seconds where effect_target_started passes on the stage
 * target query_target found, and two otherwise. the group's own target
 * doesn't count */
void onishima_select_waypoint(Task *);
/* turn Onishima toward that stage target until the stay ends, then
 * replan */
void onishima_turn_to_target(Task *);
/* depart at once while Onishima is hidden, or where build_enemy_patrol_in_range
 * fails. otherwise clear ENEMY_STOP_REQUEST, which leads here. onishima_patrol
 * runs next in every case */
void onishima_wait_for_patrol(Task *);
/* follow the path at up to twice movement->speed. depart once
 * follow_onishima_path returns 0 */
void onishima_patrol(Task *);

/* once the group's target completes, update_onishima enters
 * onishima_interrupt_effect at the first tick without a shot effect. it
 * ends any attack. onishima_resume then holds Onishima until owner->timer
 * passes movement->delay, and replans */
void onishima_interrupt_effect(Task *);
void onishima_resume(Task *);

/* knock_onishima_forward and knock_onishima_back start these. a slide
 * moves next_position along direction, losing speed each tick, until its
 * clip ends. its recovery then returns to a pending rest, or replans */
void onishima_slide_forward_light(Task *);
void onishima_slide_forward_hard(Task *);
void onishima_recover_forward(Task *);
void onishima_slide_reverse_light(Task *);
void onishima_slide_reverse_hard(Task *);
void onishima_recover_reverse(Task *);

/* the idle, run and stop steps fade out the pose they start from. idle
 * becomes run once Onishima moves in both x and z, or his heading leaves
 * slide_yaw. run becomes idle once his speed is 0 and his heading is
 * slide_yaw. slow becomes stop once he holds still in x and z, and stop
 * zeroes his speed */
void onishima_motion_idle(Task *);
void onishima_motion_run(Task *);
void onishima_motion_slow(Task *);
void onishima_motion_stop(Task *);
void onishima_motion_noop(Task *);

/* the aim, fire and lower steps lay overlay_variant's clip over the
 * stride, or over the idle clip. the fire and lower steps advance either
 * variant's frame through the A clip, and lowering ends with it. the fire
 * step also plays enemy_shared_motion_a once, as the shot effect. each
 * time the rest step's idle clip ends, it plays ONISHIMA_CLIP_REST_OVERLAY
 * once in ten, at random */
void onishima_motion_overlay_enter(Task *);
void onishima_motion_overlay_run(Task *);
void onishima_motion_overlay_exit(Task *);
void onishima_motion_enter_rest(Task *);
void onishima_motion_rest(Task *);
void onishima_motion_rest_overlay(Task *);

/* each slide hands off to its recovery clip, which returns to idle */
void onishima_motion_slide_forward_light(Task *);
void onishima_motion_slide_forward_hard(Task *);
void onishima_motion_recover_forward(Task *);
void onishima_motion_slide_reverse_light(Task *);
void onishima_motion_slide_reverse_hard(Task *);
void onishima_motion_recover_reverse(Task *);
void onishima_motion_hold(Task *);

#endif
