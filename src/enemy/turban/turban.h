/* Turban, an enemy who runs a route of regions toward the skater. at close
 * range he stops and attacks with a trail that streams from joint 9 */
#ifndef JGR_TURBAN_H
#define JGR_TURBAN_H

#include "enemy/enemy_resources.h"
#include "enemy/enemy_group.h"
#include "sound/effect_ids.h"
#include "sound/playback.h"
#include "enemy/enemy_sound.h"
#include "collision/body_model.h"

enum { TURBAN_TRAIL_POINTS = 20, TURBAN_TRAIL_SPHERES = 6 };

/* how many trail samples apart neighboring spheres ride */
#define TURBAN_SAMPLES_PER_SPHERE 3

/* the step length at which a trail sample's intensity reaches 1 */
#define TURBAN_TRAIL_FULL_STEP 5.0F

/* the indexes of turban_states. the trail moves, draws and collides only in
 * the states from TURBAN_START_TRAIL through TURBAN_END_TRAIL. update_turban,
 * draw_turban and register_turban_collision test that range by value */
enum {
    TURBAN_START,
    TURBAN_WAIT_FOR_PATH,
    TURBAN_WAIT_FOR_WAKE,
    TURBAN_PLAN_ROUTE,
    TURBAN_FOLLOW_PATH,
    TURBAN_APPROACH_TARGET,
    TURBAN_RETURN_TO_REGION,
    TURBAN_START_TRAIL,
    TURBAN_PURSUE_PLAYER,
    TURBAN_END_TRAIL,
    TURBAN_REST,
    TURBAN_WAIT_FOR_PATROL,
    TURBAN_PATROL,
    TURBAN_PREPARE_JUMP,
    TURBAN_JUMP,
    TURBAN_LAND,
    TURBAN_STATE_COUNT
};

enum {
    TURBAN_ANIM_IDLE,
    TURBAN_ANIM_RUN,
    TURBAN_ANIM_SLOW,
    TURBAN_ANIM_STOP,
    TURBAN_ANIM_WAKE,
    TURBAN_ANIM_REST,
    TURBAN_ANIM_REST_OVERLAY,
    TURBAN_ANIM_TRAIL_START,
    TURBAN_ANIM_TRAIL_LOOP,
    TURBAN_ANIM_TRAIL_END,
    TURBAN_ANIM_JUMP,
    TURBAN_ANIM_LAND,
    TURBAN_ANIM_COUNT
};

enum {
    TURBAN_CLIP_WAKE = 0,
    TURBAN_CLIP_JUMP = 1,
    TURBAN_CLIP_LAND = 2,
    TURBAN_CLIP_TILT = 4,
    TURBAN_CLIP_TRAIL_START = 6,
    TURBAN_CLIP_TRAIL_LOOP = 7,
    TURBAN_CLIP_TRAIL_END = 8,
    TURBAN_CLIP_FAST_STRIDE = 13,
    TURBAN_CLIP_SLOW = 14,
    TURBAN_CLIP_IDLE = 15,
    TURBAN_CLIP_REST_OVERLAY = 16,
    TURBAN_CLIP_STOP = 29,
    TURBAN_CLIP_STRIDE = 30
};

/* bits of owner->flags that enum EnemyFlags leaves free */
enum {
    TURBAN_RESTING = 0x10000,
    TURBAN_TRAIL_ACTIVE = 0x20000,
    TURBAN_INTERRUPT_PENDING = 0x200000,
    TURBAN_TARGET_CLEARED = 0x400000
};

enum {
    TURBAN_SFX_WAKE = 0x150000,
    TURBAN_SFX_JUMP = 0x150001,
    TURBAN_SFX_FALL = 0x150002,
    TURBAN_SFX_TRAIL_START = 0x150003,
    TURBAN_SFX_TRAIL_EXTEND = 0x150004,
    TURBAN_SFX_TRAIL_LOOP = 0x150005,
    TURBAN_SFX_TRAIL_HIT = 0x15000a
};

/* the slots of Turban.sounds. nothing stores a sound at TURBAN_SOUND_MOVE */
enum {
    TURBAN_SOUND_ACTION,
    TURBAN_SOUND_MOVE,
    TURBAN_SOUND_CONTACT,
    TURBAN_SOUND_COUNT
};

/* of TurbanSettings's fields, nothing reads max_speed, speed_change,
 * approach_distances, max_step, reach, interval, turn_step or delay */
typedef struct {
    unsigned active_ticks, rest_ticks, route_ticks;
    float move_speed, max_speed, speed_change, acceleration, deceleration;
    float attack_distance, approach_distances[2];
    float brake_distance, stop_distance, max_step;
    float near_range, far_range, view_range;
    float gravity, fall_speed, reach;
    int interval, turn_limit, turn_step, delay;
} TurbanSettings;

typedef struct {
    Task task;
    /* the EnemyTask setup_turban creates this task under. Turban's position,
     * rotation, speed, flags and timer are the owner's */
    EnemyTask *owner;
    unsigned state;
    unsigned previous_state; /* the state turban_rest returns to */
    int ticks;
    TurbanSettings *settings;
    /* where this update's state moves Turban. register_turban_collision
     * probes the ground from owner->position to it. the next update's
     * resolve_turban_contacts settles it on the hits and copies it to
     * owner->position */
    Vec3 position;
    /* owner->position as of the last animate_turban */
    Vec3 previous_position;
    /* @bug nothing writes previous_yaw, so it stays 0 from create_task.
     * turban_motion_idle and turban_motion_run compare owner->rotation.y with
     * it, so any heading but 0 reads as a turn. idle then gives way to the
     * run on its second update, and the run never gives way to idle */
    int previous_yaw;
    /* the plane normal of the ground probe's first hit. when
     * enemy_ignores_hit_tag ignores that hit, resolve_turban_contacts sets
     * ENEMY_OBSTACLE and flattens normal to a horizontal unit vector */
    Vec3 normal;
    float unused_speed;
    /* turn_delay counts down the ticks Turban holds his heading after a turn
     * along an obstacle */
    int unused_yaw, reserved[4], turn_delay;
    Vec3 last_turn;
    int turn_side;
    /* owner->position as of the last step whose region test passed. once
     * owner->position lies in no region, turban_plan_route steers Turban to
     * the center of this position's region */
    Vec3 last_valid_position;
    Vec3 destination;
    float jump_speed;
    /* a unit heading, or the zero vector for a jump straight up or down */
    Vec3 direction;
    Model *model;
    TextureList *textures;
    Model *shadow, *unused_model;
    /* animate_turban bakes pose from motion at frame. it mixes in blend at
     * blend_frame while blend is non-null. it then layers on overlay at
     * overlay_frame while overlay is non-null */
    Motion *motion, *blend, *overlay;
    /* previous_pose holds the pose a transition fades from. effect_motion
     * stays null */
    Motion *pose, *previous_pose, *effect_motion;
    /* weight is blend's share of the mix, from 0 for motion alone to 1 for
     * blend alone. transition is the weight a transition.h fade has left, 0
     * once it ends */
    float frame, blend_frame, overlay_frame, unused_frame, weight, transition;
    /* 0 until the current animation's step starts its clip. animate_turban
     * clears it whenever animation changes */
    int started;
    int animation, previous_animation;
    /* stride_frame is the clock the run and slow steps share, each advancing
     * it over its own clip. stride_weight is TURBAN_CLIP_FAST_STRIDE's share
     * of the run */
    float stride_frame, stride_weight;
    Segment *segment;
    Hit *ground_hits;
    CollisionBody *capsule;
    Hit *body_hits;
    SoundEffect *sounds[TURBAN_SOUND_COUNT];
    int fall_sound_played;
    /* joint 9's two points in model space, as update_turban_trail last
     * sampled them */
    Vec3 joint_points[2];
    /* only samples 1 to trail_length - 1 draw, collide and sound. it stays
     * below TURBAN_TRAIL_POINTS */
    int trail_length;
    /* the trail in model space. trail[0] follows joint_points[0] */
    Vec3 trail[TURBAN_TRAIL_POINTS];
    /* each sample's position before the last update_turban_trail, and its
     * step in it. the trail's filter reads trail_velocity two entries past
     * the last sample */
    Vec3 previous_trail[TURBAN_TRAIL_POINTS],
        trail_velocity[TURBAN_TRAIL_POINTS + 2];
    /* each drawn sample's step length divided by TURBAN_TRAIL_FULL_STEP, at
     * most 1 */
    float trail_intensity[TURBAN_TRAIL_POINTS];
    /* sphere j rides on sample TURBAN_SAMPLES_PER_SPHERE * j + 1. it
     * registers only while that sample is below trail_length */
    CollisionBody *spheres[TURBAN_TRAIL_SPHERES];
    Hit *sphere_hits[TURBAN_TRAIL_SPHERES];
} Turban;

#define TURBAN(task) ((Turban *)(task))

extern TurbanSettings turban_settings;
/* the collision models of Turban's body capsule and of each trail sphere */
extern CollisionModel turban_body_23, turban_body_27;

/* joint 9's two points, which the trail starts from. every Turban shares
 * turban_joints, so update_turban_trail points its dst at the task's
 * joint_points before each sample */
extern JointPoints *turban_joints;
extern BoundingSphere turban_bounds;
extern Vec3 turban_origin, turban_quad[4];

/* update_turban runs turban_states[state], then animate_turban runs
 * turban_motion_steps[animation]. a state sets animation, and a step can
 * change it when its clip ends */
extern TaskCallback turban_motion_steps[TURBAN_ANIM_COUNT];
extern TaskCallback turban_states[TURBAN_STATE_COUNT];

/* init_turban allocates the task's two poses, ground probe and collision
 * bodies. destroy_turban frees them and the task's effect ID */
void init_turban(Turban *enemy);
void destroy_turban(Task *);
void update_turban(Task *);

/* read the hits register_turban_collision registered in the update before.
 * while Turban moves, settle position on the ground probe's hits and move
 * owner there. play TURBAN_SFX_TRAIL_HIT at the first trail sphere with a
 * hit */
void resolve_turban_contacts(Turban *);
void animate_turban(Turban *enemy);
void register_turban_collision(Turban *enemy);

/* sample joint 9 and move the trail one tick. with trail_length 0, every
 * sample moves to trail[0] */
void update_turban_trail(Turban *);
void draw_turban(Task *);
void draw_turban_trail(Turban *);

/* raise owner->speed by acceleration, up to speed. a faster owner drops to
 * speed at once */
void accelerate_turban(Turban *, float);
/* count owner->timer up. once it has reached active_ticks, Turban rests in
 * TURBAN_REST for rest_ticks, then resumes the state he left */
void rest_turban_if_due(Turban *);
/* look in the first of enemy_triggers whose radius holds the owner. set
 * destination to the last of its entries that doesn't lie exactly opposite
 * direction, horizontally. return 1, or 0 when no trigger holds the owner */
int choose_turban_jump(Turban *);

/* turn owner->rotation toward the skater by at most turn_limit, and point
 * direction along it */
void aim_turban_at_player(Turban *);

/* move position one tick of the jump: owner->speed along direction, and
 * jump_speed up. gravity then comes off jump_speed. at an obstacle, Turban
 * first steps off it along normal, and owner->speed drops to 0 */
void step_turban_jump(Turban *);

/* add TURBAN_CLIP_TILT to the pose for owner->rotation.x, a pitch. the
 * clip's frame is 0 at a pitch of ANGLE_QUARTER_TURN / 2 or more. it is 10
 * at -4551, -25 degrees, or less. it nears 6 as the pitch nears 0 */
void tilt_turban(Turban *);
/* play the run's two stride clips at stride_frame, and advance it.
 * TURBAN_CLIP_FAST_STRIDE's share rises with owner->speed */
void blend_turban_stride(Turban *);

/* step position toward owner->path's point, turning by at most turn_limit,
 * and take the next node on arrival. return 0 at the path's end, or on
 * taking its last node when that node is no crossing. return 1 otherwise */
int follow_turban_path(Turban *);
/* turn owner toward owner->target, or along an obstacle, and step position
 * at owner->speed. within brake_distance, owner->speed first loses
 * deceleration, down to 0. while still above the skater's speed, it loses
 * deceleration again, down to that speed. return the horizontal distance to
 * the target less owner->speed. return 0 within stop_distance, without
 * turning or stepping. outside TURBAN_RETURN_TO_REGION, return -1 without
 * stepping when the step would end in no region */
float move_turban_to_target(Turban *);

/* the idle, run and stop steps start their clips with a transition.h fade
 * from the pose Turban had */
void turban_motion_idle(Task *);
void turban_motion_run(Task *);
void turban_motion_slow(Task *);
void turban_motion_stop(Task *);
void turban_motion_wake(Task *);
void turban_motion_rest(Task *);
void turban_motion_rest_overlay(Task *);

/* the trail's loop step never ends on its own: turban_pursue_player starts
 * the end clip */
void turban_motion_trail_start(Task *);
void turban_motion_trail_loop(Task *);
void turban_motion_trail_end(Task *);

/* the jump step holds its clip's last frame until turban_jump, on the
 * ground, starts the landing */
void turban_motion_jump(Task *);
void turban_motion_land(Task *);

/* Turban starts hidden. turban_wait_for_path shows him only once his
 * position lies out of the camera's view or beyond view_range of it. he
 * wakes once poll_enemy_trigger passes, and plans his route when the wake clip
 * ends */
void turban_start(Task *);
void turban_wait_for_path(Task *);
void turban_wait_for_wake(Task *);
void turban_plan_route(Task *);
void turban_follow_path(Task *);
void turban_approach_target(Task *);
void turban_return_to_region(Task *);

/* the trail states leave position where it is. turban_pursue_player aims
 * Turban at the skater until ticks passes GAME_TICKS_PER_SECOND. the skater
 * horizontally beyond attack_distance, or player_region below 0, ends
 * it sooner. each of the three starts the end clip. a cleared
 * ENEMY_ATTACK_REQUEST goes to TURBAN_END_TRAIL without it */
void turban_start_trail(Task *);
void turban_pursue_player(Task *);
void turban_end_trail(Task *);
void turban_rest(Task *);

/* update_turban puts Turban in TURBAN_WAIT_FOR_PATROL while
 * ENEMY_STOP_REQUEST is set. he departs at once if hidden, beyond
 * view_range of the skater, or without a patrol path. otherwise
 * turban_patrol runs the path at up to twice move_speed, and he departs at
 * its end */
void turban_wait_for_patrol(Task *);
void turban_patrol(Task *);

/* turban_follow_path enters TURBAN_PREPARE_JUMP once choose_turban_jump has
 * set destination. turban_prepare_jump launches Turban to land there, and
 * turban_land brakes him until the landing clip ends */
void turban_prepare_jump(Task *);
void turban_jump(Task *);
void turban_land(Task *);

#endif
