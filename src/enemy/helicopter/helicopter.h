#ifndef JGR_HELICOPTER_H
#define JGR_HELICOPTER_H

#include "enemy/waypoint.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_groups.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_sound.h"
#include "sound/playback.h"

/* Helicopter.variant. init_helicopter sets HELICOPTER_STANDARD, and
 * init_alternate_helicopter sets HELICOPTER_HEAVY. setup_helicopter then
 * makes an ENEMY_HEAVY_HELICOPTER_ALT spawn HELICOPTER_HIGH_ALTITUDE. any
 * variant but HELICOPTER_STANDARD fires the heavy bank's shots and plays its
 * sounds */
enum HelicopterVariant {
    HELICOPTER_STANDARD,
    HELICOPTER_HEAVY,
    HELICOPTER_HIGH_ALTITUDE
};

/* helicopter_motion_steps' indices, which step holds.
 * update_helicopter_motion clears started when step changes, and each
 * step's callback starts its clip while started is 0 */
enum HelicopterAnimation {
    HELICOPTER_ANIM_MOVE,
    HELICOPTER_ANIM_START_DESCENT,
    HELICOPTER_ANIM_DESCEND,
    HELICOPTER_ANIM_FINISH_DESCENT,
    HELICOPTER_ANIM_FADE_PART,
    HELICOPTER_ANIM_FADE_PARTS,
    HELICOPTER_ANIM_HOLD
};

/* play_enemy_sound codes. the high half is the group, and the low half
 * the sample. the standard bank's group is 0xd, and the heavy bank's
 * 0xf. a _BURST code starts a burst of beams, and a _SHOTS code a pair of
 * shots. a _PARTS code plays with each landing motion */
#define HELICOPTER_SFX_BURST 0xd0000
#define HELICOPTER_SFX_SHOTS 0xd0001
#define HELICOPTER_SFX_PARTS 0xd0002
#define HEAVY_HELICOPTER_SFX_BURST 0xf0000
#define HEAVY_HELICOPTER_SFX_SHOTS 0xf0001
#define HEAVY_HELICOPTER_SFX_PARTS 0xf0002

/* helicopter_detail_actions' indices, which detail_action holds.
 * update_helicopter runs detail_action's entry while HELICOPTER_DETAIL_ACTIVE
 * is set */
enum HelicopterDetail {
    HELICOPTER_DETAIL_START,
    HELICOPTER_DETAIL_FIRE,
    HELICOPTER_DETAIL_WAIT
};

/* Helicopter.motions' clips */
#define HELICOPTER_CLIP_FLIGHT 0
#define HELICOPTER_CLIP_LOOP 1
#define HELICOPTER_CLIP_START_DESCENT 2
#define HELICOPTER_CLIP_DESCEND 3
#define HELICOPTER_CLIP_FINISH_DESCENT 4
#define HELICOPTER_CLIP_LAYER 5
#define HELICOPTER_CLIP_HOVER 6

/* the frames of extra_motions[1] at which the second and the third group
 * of parts start. extra_motions[1] is the alternate model's clip after
 * landing */
#define HELICOPTER_PARTS_2_FRAME 17
#define HELICOPTER_PARTS_3_FRAME 22

/* a bank's flight and attacks. near_range and far_range are helicopter_fade's
 * start and end, which draw_helicopter scales by enemy_view_scale. distance is
 * how near a target counts as reached. detail_range is how near the skater
 * the attachment may fire. a run fires count pairs of shots, duration ticks
 * apart. interval ticks then pass before another */
typedef struct {
    float acceleration, speed_step, descent_step;
    float near_range, far_range, distance, aim_range, detail_range,
        descent_range;
    int angle_limit, turn_step, tilt_step, tilt_limit;
    unsigned short count, interval;
    unsigned short duration, reserved;
} HelicopterMovement;

/* helicopter_actions' indices, which action holds */
enum {
    HELICOPTER_START,
    HELICOPTER_WAIT_FOR_PATH,
    HELICOPTER_SELECT_STOP,
    HELICOPTER_FOLLOW_ROUTE,
    HELICOPTER_BRAKE,
    HELICOPTER_TURN,
    HELICOPTER_APPROACH_PLAYER,
    HELICOPTER_TRACK_PLAYER,
    HELICOPTER_START_DESCENT,
    HELICOPTER_DESCEND,
    HELICOPTER_RESUME_ROUTE,
    HELICOPTER_ADVANCE_ROUTE,
    HELICOPTER_BRAKE_FOR_TURN,
    HELICOPTER_FACE_PLAYER,
    HELICOPTER_APPROACH_STOP,
    HELICOPTER_PREPARE_LANDING,
    HELICOPTER_LAND,
    HELICOPTER_START_PULSES,
    HELICOPTER_EMIT_PULSES,
    HELICOPTER_ACTION_COUNT
};

/* the helicopter's own bits of enemy->flags, beside those of enum
 * EnemyFlags. HELICOPTER_CONTACT is ENEMY_OBSTACLE's bit */
enum {
    HELICOPTER_CONTACT = 0x200,
    HELICOPTER_CULLED = 0x20000,
    HELICOPTER_ALLOW_DETAIL = 0x40000,
    HELICOPTER_ALLOW_AIM = 0x80000,
    HELICOPTER_LOCK_DIRECTION = 0x100000,
    HELICOPTER_DETAIL_ACTIVE = 0x400000,
    HELICOPTER_STOP_AHEAD = 0x800000,
    HELICOPTER_DRAW_PARTS = 0x1000000,
    HELICOPTER_AT_NEAREST_POINT = 0x2000000
};

typedef struct Helicopter Helicopter;
struct Helicopter {
    Task task;
    EnemyTask *enemy;
    unsigned char action, unused_action, reserved, phase;
    unsigned char started, step, last_step, detail_action;
    short ticks, stop_index;
    HelicopterMovement *movement;
    EnemyActionTiming *timing;
    short index;
    signed char variant, pulse_index;
    float brake_distance;
    unsigned brake_ticks;
    int reserved_braking[4];
    short direction, reserved_direction;
    Vec3 next_position;
    Angles aim;
    /* count counts what is left of a run of shots or a burst of beams.
     * interval counts down to a burst's next beam, and cooldown the ticks
     * before can_aim_helicopter allows another run. aim_helicopter_detail
     * sets history_index from history_delay. nothing sets history_delay,
     * and nothing reads history_index */
    short count, history_index, history_delay, interval, joint_index, cooldown;
    int player_ahead;
    Vec3 velocity;
    int yaw, previous_yaw, tilt;
    int reserved_velocity[3];
    /* the attachment's model sits at origin, turned by aim. its beams start
     * at origin */
    Vec3 origin;
    int turn_limit, blocked;
    BoundingSphere *bounds;
    unsigned point_count;
    EnemyWaypoint *points;
    Model *model, *secondary;
    TextureList *textures;
    Model *alternate, *alternate_low;
    TextureList *alternate_textures;
    Model *detail_model, *shadow;
    Motion **motions, **extra_motions;
    Motion *motion, *blend, *layer, *baked, *detail, *loop;
    float frame, blend_frame, layer_frame, detail_frame, loop_frame,
        flight_frame, mix;
    Model **part_models;
    Motion **part_motions;
    TextureList *part_textures;
    float part_frame[3], part_fade[6];
    Segment *segment;
    Hit *hits;
    CollisionBody *body, *model_body;
    CollisionGroup *group;
    SoundEffect *sound, *extra_sound;
    void (*draw)(Helicopter *, int);
};

/* init_helicopter and init_alternate_helicopter point movement and timing
 * at these. the two movements differ only in a run's count, interval and
 * duration. helicopter_land moves bounds from helicopter_bounds to
 * helicopter_alternate_bounds */
extern HelicopterMovement helicopter_movement, alternate_helicopter_movement;
extern EnemyActionTiming helicopter_timing, alternate_helicopter_timing;
extern BoundingSphere helicopter_bounds, helicopter_alternate_bounds;
typedef void (*HelicopterAction)(Helicopter *);

extern TaskCallback helicopter_motion_steps[];
extern HelicopterAction helicopter_actions[HELICOPTER_ACTION_COUNT];
extern HelicopterAction helicopter_detail_actions[];
extern CollisionModel helicopter_body_model, helicopter_right_model,
    helicopter_left_model;
/* points on the helicopter's joints, which motion_points places in the world.
 * helicopter_joint1_targets holds two on joint 1. dst[0] is the attachment's
 * origin, and dst[1] a point behind it on its line of aim.
 * helicopter_joint0_targets holds four pairs of launch points on joint 0, which
 * helicopter_track_player takes in turn by joint_index. all four pairs write
 * their world positions into one pair of Vec3s */
extern JointPoints *helicopter_joint1_targets, *helicopter_joint0_targets[];

/* helicopter_joint0_targets' length */
#define HELICOPTER_JOINT0_TARGETS 4

/* the points where the landed helicopter's pulses start, one at each in
 * turn. they are relative to the helicopter and turned by its yaw alone */
extern Vec3 helicopter_pulse_points[];

/* helicopter_pulse_points' length */
#define HELICOPTER_PULSE_POINTS 14

/* return 1 where the skater lies ahead of the helicopter along velocity,
 * and 0 otherwise */
int helicopter_player_ahead(Helicopter *v);

/* helicopter_fade's results. nothing returns 2 */
#define HELICOPTER_UNSEEN 0
#define HELICOPTER_NEAR 1
#define HELICOPTER_FADING 3

/* test bounds, placed by the current matrix, against the view. it returns
 * HELICOPTER_UNSEEN where the sphere lies outside the view or past end.
 * otherwise it sets the render state the helicopter draws with. it returns
 * HELICOPTER_NEAR where bounds' center lies nearer than start. beyond start
 * it returns HELICOPTER_FADING, and sets helicopter_material's alpha. that
 * alpha falls from 0 at start to -1 at end. start must be less than end */
int helicopter_fade(BoundingSphere *bounds, float start, float end);

void helicopter_motion_move(Task *);
void helicopter_motion_start_descent(Task *);
void helicopter_motion_descend(Task *);
void helicopter_motion_finish_descent(Task *);
void helicopter_motion_fade_part(Task *);
void helicopter_motion_fade_parts(Task *);
void helicopter_motion_hold(Task *);

void helicopter_start(Helicopter *);
void helicopter_wait_for_path(Helicopter *);
void helicopter_select_stop(Helicopter *);
void helicopter_follow_route(Helicopter *);
void helicopter_brake(Helicopter *);
void helicopter_turn(Helicopter *);
void helicopter_approach_player(Helicopter *);
void helicopter_track_player(Helicopter *);
void helicopter_start_descent(Helicopter *);
void helicopter_descend(Helicopter *);
void helicopter_resume_route(Helicopter *);
void helicopter_advance_route(Helicopter *);
void helicopter_brake_for_turn(Helicopter *);
void helicopter_face_player(Helicopter *);
void helicopter_approach_stop(Helicopter *);
void helicopter_prepare_landing(Helicopter *);
void helicopter_land(Helicopter *);
void helicopter_start_pulses(Helicopter *);
void helicopter_emit_pulses(Helicopter *);

/* start a burst of timing->repeat_count beams. its first beam fires
 * timing->interval ticks later, and the rest timing->repeat_ticks ticks
 * apart. each aims at the skater's newest enemy_player_history sample */
void helicopter_start_detail(Helicopter *);
/* fire the burst's beams. a beam is BEAM_HIT while ENEMY_AIM_PENDING is
 * set, and BEAM_GROUND otherwise. within timing->warning_ticks of a beam,
 * this probes the line to the skater and sets ENEMY_AIM_PENDING.
 * ENEMY_AIM_STARTED limits the probe to one a burst. a blocked line or a
 * failed enemy_can_target_player clears ENEMY_AIM_PENDING. so does a
 * skater who skates with boost_timer set. route_guide_active ends the
 * burst at once */
void helicopter_fire(Helicopter *);
/* wait timing->interval ticks, then start another burst. its first beam
 * fires on the next tick, before its probe, so it is BEAM_GROUND. once
 * can_start_helicopter_detail fails, end the attachment instead */
void helicopter_wait_to_fire(Helicopter *);

void bank_helicopter(Helicopter *);
/* descend_helicopter, approach_helicopter_landing and land_helicopter each
 * register a ground probe along their step to next_position. the next call
 * reads its hits through accept_helicopter_ground or
 * accept_helicopter_contact. on a hit, each of the two sets
 * HELICOPTER_CONTACT and clears ENEMY_AIRBORNE. without one, it does the
 * reverse. each then moves position to next_position.
 * accept_helicopter_ground first moves next_position to the first hit */
void accept_helicopter_ground(Helicopter *);
void accept_helicopter_contact(Helicopter *);
/* probe_helicopter_ground and probe_helicopter_ahead probe from
 * HELICOPTER_PROBE_RISE above position to HELICOPTER_PROBE_DROP below
 * next_position */
#define HELICOPTER_PROBE_RISE 5
#define HELICOPTER_PROBE_DROP 1
void probe_helicopter_ground(Helicopter *);
void probe_helicopter_landing(Helicopter *);
void probe_helicopter_ahead(Helicopter *);
void set_helicopter_braking(Helicopter *);

/* create_task runs init_helicopter for the standard bank and
 * init_alternate_helicopter for the heavy one. setup_helicopter sets enemy,
 * points and point_count once it returns */
void init_helicopter(Task *task);
void init_alternate_helicopter(Task *task);
void init_helicopter_common(Helicopter *);
void destroy_helicopter(Task *task);
void update_helicopter(Task *task);
void draw_helicopter(Task *task);

void advance_helicopter(Helicopter *);
/* turn enemy->rotation.y toward *enemy->target, by at most
 * movement->tilt_step. it returns 1 once the helicopter faces the
 * target */
int turn_helicopter(Helicopter *);
/* move enemy->speed toward points[index]'s speed, then turn toward
 * *enemy->target and step along the heading. it returns 1 once the target
 * lies nearer than movement->distance, and then doesn't turn */
int move_helicopter(Helicopter *);
void next_helicopter_point(Helicopter *);
/* fill two Vec3s with the skater's position one and two ticks ahead, at
 * its velocity */
void helicopter_target_points(Helicopter *, Vec3 *);
/* step toward the target in xz, and lower next_position by
 * movement->descent_step while ENEMY_AIRBORNE is set. it returns 1 once
 * the target lies nearer than movement->distance in xz */
int descend_helicopter(Helicopter *);
/* return 1 on HELICOPTER_CONTACT, or once the target lies nearer than
 * movement->distance */
int approach_helicopter_landing(Helicopter *);
/* lower next_position by movement->descent_step a tick while
 * ENEMY_AIRBORNE is set. it returns 1 once the flag clears */
int land_helicopter(Helicopter *);
/* whether a run of shots may start. it needs HELICOPTER_ALLOW_AIM, and
 * none of route_guide_active, HELICOPTER_DETAIL_ACTIVE,
 * ENEMY_TARGET_COMPLETE or cooldown. the skater must lie within
 * movement->aim_range. a HELICOPTER_HIGH_ALTITUDE helicopter needs the
 * skater above y 120 instead, and poll_enemy_trigger to pass */
int can_aim_helicopter(Helicopter *);
/* set stop_index and direction toward a WAYPOINT_STOP. two searches walk
 * from index, forward and backward, a waypoint a step. ahead adds the
 * distance of each waypoint the forward search leaves. behind adds that of
 * each waypoint the backward search reaches. a search that reaches a stop
 * waits there. it takes the stop once its sum is no more than the other's.
 * the forward search tests first. where the backward search reaches a
 * stop, behind adds the distance of the waypoint before the stop instead.
 * without a stop in point_count steps, both stay */
void find_helicopter_stop(Helicopter *);
/* target the waypoint after index if it is a WAYPOINT_STOP, whatever the
 * direction, and set HELICOPTER_STOP_AHEAD. otherwise target the next
 * waypoint along direction that isn't WAYPOINT_SPECIAL */
void next_helicopter_stop(Helicopter *);

/* create a shot as a child task of v, at *origin and aimed at *target. it
 * copies both. variant picks the bank as Helicopter.variant does */
void create_helicopter_effect(Helicopter *, Vec3 *, Vec3 *, int);
/* the two Helicopter.draw functions. draw is draw_helicopter_model until
 * helicopter_prepare_landing sets draw_helicopter_parts. detail is
 * helicopter_fade's result, HELICOPTER_NEAR or HELICOPTER_FADING */
void draw_helicopter_parts(Helicopter *, int);
void draw_helicopter_model(Helicopter *v, int detail);
void update_helicopter_motion(Helicopter *);
/* sample helicopter_joint1_targets. origin takes dst[0], and aim the
 * direction from dst[1] to dst[0] */
void aim_helicopter_detail(Helicopter *);
/* whether the attachment may fire. it needs HELICOPTER_ALLOW_DETAIL, and
 * neither route_guide_active nor ENEMY_TARGET_COMPLETE. the skater must lie
 * ahead, within movement->detail_range */
int can_start_helicopter_detail(Helicopter *);
void choose_helicopter_direction(Helicopter *v);
/* return 1 without turning where distance is below movement->distance */
int steer_helicopter(Helicopter *v, Vec3 *delta, float distance);

/* helicopter_fade sets this one's alpha in place */
extern NinjaMaterial helicopter_material;
/* draw_enemy_prop and draw_enemy_prop_command start from copies of these.
 * no helicopter code reads either */
extern NinjaMaterial enemy_prop_material, enemy_prop_command_material;

/* start HELICOPTER_CLIP_LAYER on a tick detail_frame is 0, as a burst
 * begins, and play it once. update_helicopter_motion calls this while
 * HELICOPTER_DETAIL_ACTIVE is set */
void update_helicopter_layer(Helicopter *);

#endif
