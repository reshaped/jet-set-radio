/* the sniper, ENEMY_SNIPER. setup_beam_task creates a BeamTask under the
 * placement's EnemyTask, its owner. the sniper's sight line runs from
 * BeamTask.origin to an entry of enemy_player_history */
#ifndef JGR_BEAM_H
#define JGR_BEAM_H

#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "enemy/enemy_group.h"
#include "collision/body_model.h"

/* BeamTask.state. update_beam_task runs its entry of enemy_beam_states each
 * tick. the retreat states turn the sniper away from the skater and run it
 * until it is culled. then it departs. check_beam_state starts the retreat on
 * the skater's contact while the sniper is shown, except in SNIPER_TRACK and
 * SNIPER_MOVE_RETREAT */
enum SniperState {
    SNIPER_SETUP,
    /* the sniper shows once its fade test has culled it, so it appears out of
     * view. a stop request before then ends it */
    SNIPER_WAIT,
    /* polls poll_enemy_trigger when owner->timer runs out. a stop request or a
     * skater ahead within range starts the retreat */
    SNIPER_CHECK_PATH,
    /* aims, and fires when owner->timer runs out. a skater ahead within range
     * starts the retreat */
    SNIPER_TRACK,
    SNIPER_FIRE,
    SNIPER_WAIT_FOR_RESET, /* until SNIPER_ANIM_FIRE ends */
    SNIPER_AIM_RETREAT,
    SNIPER_TURN_RETREAT,
    SNIPER_MOVE_RETREAT
};

/* BeamTask.animation. animate_beam_task runs its entry of
 * enemy_beam_animations each tick, after the state's */
enum SniperAnimation {
    SNIPER_ANIM_TURN,
    SNIPER_ANIM_FIRE, /* becomes SNIPER_ANIM_TURN as its clip ends */
    SNIPER_ANIM_BEGIN_RETREAT, /* becomes SNIPER_ANIM_RETREAT as it ends */
    SNIPER_ANIM_RETREAT
};

/* indexes into sniper_motions. variant 0 plays the clips without ALT. any
 * other variant plays the ALT clip where there is one. TURN_POSITIVE plays
 * while the yaw grows, and TURN_NEGATIVE while it shrinks. ALT_TURN_POSITIVE
 * overlays an aim at a greater yaw than the body's, and ALT_TURN_NEGATIVE one
 * at a lesser yaw. nothing plays entry 8 */
#define SNIPER_CLIP_IDLE 0
#define SNIPER_CLIP_FIRE 1
#define SNIPER_CLIP_BEGIN_RETREAT 2
#define SNIPER_CLIP_ALT_IDLE 3
#define SNIPER_CLIP_ALT_FIRE 4
#define SNIPER_CLIP_ALT_BEGIN_RETREAT 5
#define SNIPER_CLIP_RETREAT 6
#define SNIPER_CLIP_RETREAT_SLOW 7
#define SNIPER_CLIP_TURN_POSITIVE 9
#define SNIPER_CLIP_TURN_NEGATIVE 10
#define SNIPER_CLIP_ALT_TURN_POSITIVE 11
#define SNIPER_CLIP_ALT_TURN_NEGATIVE 12

/* the sniper's bits of its owner's EnemyTask.flags */
enum SniperFlags {
    SNIPER_CULLED = 0x10000, /* draw_beam_task's last fade test culled it */
    SNIPER_HIT = 0x20000, /* the sight line's capsule has hits */
    /* this shot's lock has begun. the flag stops the lock from starting again
     * before the shot */
    SNIPER_AIM_STARTED = 0x40000,
    /* the lock holds. the sniper aims at the newest entry of
     * enemy_player_history, and its shot is a BEAM_HIT */
    SNIPER_LOCKED = 0x80000
};

/* codes for play_enemy_sound: samples 0 and 2 of group 16, ENEMY_SNIPER's
 * bank */
#define SNIPER_SFX_WAKE 0x100000
#define SNIPER_SFX_ONISHIMA 0x100002

/* the type of enemy_beam_settings. speeds are units a tick, and gravity and
 * acceleration are units a tick gained each tick */
typedef struct {
    /* the depths set_enemy_fade takes as start and end */
    float near_range, far_range;
    /* the most the yaw turns in a tick, in 1/65536 turns */
    int turn_step;
    float fall_speed, gravity, reserved;
    float max_speed, acceleration;
    /* range is how near a skater ahead starts the retreat. history_scale is
     * how many ticks the aim lags the skater for each unit a tick of speed */
    float range, history_scale;
    /* delay is the ticks between polls of the path trigger, and the ticks of
     * tracking before a shot. cooldown is the ticks SNIPER_CHECK_PATH waits
     * after a shot. the lock begins lock_ticks ticks before a shot */
    unsigned delay, cooldown, lock_ticks;
} BeamSettings;

/* an NJS_POLYGON_VTX, whose color is ARGB */
typedef struct {
    Vec3 position;
    unsigned color;
} BeamVertex;

/* the sight line's red, opaque, and with alpha 0 where its end fades out */
#define BEAM_COLOR 0xffff0000
#define BEAM_FADE_COLOR 0xff0000

extern BeamSettings enemy_beam_settings;
typedef struct {
    BeamVertex vertices[6];
} BeamStrip;

/* draw_beam_segment draws a copy. vertices 0 and 1 hold the offsets of the
 * sight line's edges, and it fills the rest */
extern BeamStrip enemy_beam_vertices;

/* variant is the placement's count less 1. variant 0 collides as
 * enemy_beam_body, and turns rotation to aim. any other variant collides as
 * enemy_panel_model, and shows its aim by an overlay. rotation.y is the drawn
 * yaw, and the owner's rotation gives the pitch and roll */
typedef struct {
    Task task;
    EnemyTask *owner;
    int state;
    Vec3 next_position; /* where check_beam_ground next moves the owner */
    int reserved;
    unsigned short variant;
    short history_index; /* the entry aimed at while not SNIPER_LOCKED */
    float vertical_speed;
    /* the normal of the probe's first hit, when ground probes skip its tag */
    Vec3 normal;
    Vec3 direction; /* the owner's facing at SNIPER_SETUP */
    Vec3 previous;
    /* turn_side is turn_perpendicular's toward_facing, the side the owner
     * turns along an obstacle. it is 0 or 1 by chance each tick the owner has
     * ENEMY_OBSTACLE. target_yaw faces away from the skater, and the retreat
     * turns to it */
    int turn_side, target_yaw;
    Angles rotation;
    /* variant 0's yaw before this tick's aim, or another variant's aim yaw */
    int previous_yaw;
    Vec3 origin; /* the sight line's start, dst[0] of enemy_beam_points */
    int blocked; /* the lock's BEAM_PROBE result, 1 once the line is blocked */
    TextureList *textures;
    Model *model, *far_model, *part_model, *shadow;
    Motion *motion, *blend_motion, *overlay_motion, *pose, *part_motion;
    float frame, blend_frame, overlay_frame, part_frame, effect_frame, blend;
    int started, animation, previous_animation;
    Segment *segment;
    CollisionBody *body, *beam;
    CollisionGroup *group;
    /* hits is the hits of body, or of group for a variant other than 0. in
     * SNIPER_MOVE_RETREAT they are the ground probe's. beam_hits is the hits
     * of beam, the sight line's capsule */
    Hit *hits, *beam_hits;
    struct SoundEffect *sound;
} BeamTask;

/* &enemy_player_history[i], spelled as 3 * i floats */
#define BEAM_SAMPLE(i)                                                         \
    ((Vec3 *)((char *)enemy_player_history +                                   \
              (((int)(i) << 1) + (unsigned)(i)) * sizeof(float)))

extern TaskCallback enemy_beam_states[], enemy_beam_animations[];

/* the sphere draw_beam_task tests with set_enemy_fade */
extern BoundingSphere enemy_beam_bounds;
/* enemy_beam_model is the sight line's capsule, enemy_beam_segment.
 * enemy_beam_body is variant 0's body */
extern CollisionModel enemy_beam_model, enemy_beam_body;

/* two points on joint 9, posed into dst. dst[0] is the sight line's origin,
 * and the shot's part faces away from dst[1] */
extern JointPoints *enemy_beam_points;
/* each tick of SNIPER_TRACK, update_beam_segment sets a to origin and b to
 * the entry the sniper aims at */
extern CapsuleBounds enemy_beam_segment;

/* the BeamTask's callbacks. update_beam_task and draw_beam_task do nothing
 * once the owner has ENEMY_DEPARTED. draw_beam_task sets or clears
 * SNIPER_CULLED by set_enemy_fade, even while the owner has ENEMY_HIDDEN */
void init_beam_task(Task *task);
void destroy_beam_task(Task *task);
void update_beam_task(Task *task);
void draw_beam_task(Task *task);
/* pose the sniper by its animation's callback, unless the owner has
 * ENEMY_DEPARTED or ENEMY_HIDDEN. a new animation starts with started 0, and
 * with no blend or overlay */
void animate_beam_task(Task *task);
/* return 1 if the skater is within enemy_beam_settings.range and in front of
 * direction, else 0 */
int beam_player_ahead_in_range(Task *task);
/* aim at the newest entry of enemy_player_history while the owner has
 * SNIPER_LOCKED, else at history_index's */
void aim_beam_task(Task *task);
/* move_beam_task steps next_position along the owner's facing, and
 * register_beam_task probes the ground across the step. on the next update,
 * check_beam_ground moves the owner there, onto the ground the probe found or
 * falling. outside SNIPER_MOVE_RETREAT, register_beam_task registers the body
 * instead, or the group for a variant other than 0. it registers nothing
 * while the sniper is culled or hidden */
void move_beam_task(Task *task);
void check_beam_ground(Task *task);
void check_beam_state(Task *task);
void register_beam_task(Task *task);
void update_beam_segment(Task *task);
/* draw the sight line from origin. the line ends at the newest entry of
 * enemy_player_history while the owner has SNIPER_HIT. it ends otherwise at
 * history_index's, and runs on past it, fading out. origin and the entries are
 * world positions. draw_beam_segment pops the matrix stack's top, which
 * draw_tasks pushed, and draws under the matrix below. it returns with a copy
 * of that matrix pushed in the top's place */
void draw_beam_segment(Task *task);

#define BEAM(task) ((BeamTask *)(task))

/* the entries of enemy_beam_animations, in SniperAnimation order */
void beam_motion_turn(Task *);
void beam_motion_fire(Task *);
void beam_motion_begin_retreat(Task *);
void beam_motion_retreat(Task *);

/* the entries of enemy_beam_states, in SniperState order */
void beam_start(Task *);
void beam_wait_for_activation(Task *);
void beam_check_path(Task *);
void beam_track(Task *);
void beam_fire(Task *);
void beam_wait_for_reset(Task *);
void beam_aim_retreat(Task *);
void beam_turn_retreat(Task *);
void beam_move_retreat(Task *);

#endif
