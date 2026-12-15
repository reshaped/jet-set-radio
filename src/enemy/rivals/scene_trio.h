#ifndef JGR_SCENE_TRIO_H
#define JGR_SCENE_TRIO_H

#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_sound.h"
#include "collision/body_model.h"
#include "menu/player_selection.h"
#include "sound/playback.h"
#include "stages/stage_targets.h"

/* Trio.state, which indexes scene_enemy_actions */
#define TRIO_START 0
/* nothing enters TRIO_WAIT, so scene_trio_poll_flags never runs */
#define TRIO_WAIT 1
#define TRIO_TRY_TURN 2
#define TRIO_TURN_AND_MOVE 3
#define TRIO_LEAVE 4
#define TRIO_WAIT_FOR_MOTION 5

/* Trio.animation, which indexes trio_motion_steps and Trio.motions */
#define TRIO_ANIM_IDLE 0
#define TRIO_ANIM_MOVE 1
#define TRIO_ANIM_REACT 2

/* the trio's bits in its owner's flags. scene_trio_start sets TRIO_CULLED,
 * and draw_scene_trio keeps it set while it culls the trio */
#define TRIO_CULLED 0x10000
/* set once the trio throws its pickups, or once it is farther than
 * movement[1].distance from origin. skater contact does nothing once it is
 * set */
#define TRIO_THROWN 0x20000
/* set by turn_scene_enemy, and kept from then on */
#define TRIO_TURNING 0x40000
/* the spray shows this tick. update_scene_trio clears it each tick, before
 * aim_scene_enemy_spray can set it */
#define TRIO_SPRAYING 0x80000

/* a thrown model's state, which indexes thrown_model_steps */
enum ThrownModelState { THROWN_LAUNCH, THROWN_FLY, THROWN_IMPACT };

/* the throw types, each the pickup a throw target's variant selects. each is
 * named for the BODY_ part of the pickup it lands as. throw_scene_model throws
 * nothing for another variant */
#define THROW_SPRAY_ONE 3
#define THROW_SPRAY_FIVE 4
#define THROW_HEALTH_SMALL 5
#define THROW_HEALTH_LARGE 6

/* a trio's spawn data. the first record places the trio, and its variant
 * selects the crew's textures. each later record is a throw target, whose
 * variant is a throw type */
typedef struct {
    Vec3 position;
    Angles rotation;
    unsigned variant;
} TrioSpawn;

/* a rival crew's task, the child of its owner. nothing reads previous,
 * joint_position or shadow */
typedef struct {
    Task task;
    /* the owner, which holds the trio's position, rotation, speed and flags */
    EnemyTask *enemy;
    unsigned state;
    /* where the trio moves next. resolve_scene_enemy moves the owner there */
    Vec3 position;
    float reserved, vertical_speed;
    /* an obstacle's surface normal, which move_scene_enemy turns along */
    Vec3 normal;
    /* direction is the owner's facing at scene_trio_start */
    Vec3 direction, previous;
    /* turn_side is 0 or 1, the side move_scene_enemy turns along an obstacle.
     * yaw is the heading turn_scene_enemy chose */
    int turn_side, yaw;
    Angles spray_rotation;
    /* origin is the owner's position at scene_trio_start */
    Vec3 origin, spray_position;
    Vec3 joint_position;
    TextureList *textures, *low_textures;
    /* model draws at full detail, and low_model at low detail or fading. the
     * callers of turn_scene_enemy copy turned_model into model and
     * turned_low_model into low_model */
    Model *model, *turned_model, *low_model, *turned_low_model, *shadow;
    Model *spray_model;
    TextureList *spray_textures;
    Motion **motions;
    /* blend is only ever set to 0, so animate_scene_enemy never mixes.
     * turn_scene_enemy starts the overlay, which plays once. draw_scene_trio
     * draws it at scene_enemy_action_targets[0].dst, where joint 11 was at
     * the last motion_points call by any trio */
    Motion *motion, *blend, *pose, *spray_motion, *overlay;
    /* stride keeps the run clip's frame, so the run resumes where it left
     * off */
    float frame, blend_frame, stride, target_frame;
    float spray_frame, overlay_frame, weight;
    int started, animation, previous_animation;
    Segment *segment;
    CollisionBody *body;
    Hit *hits, *body_hits;
    unsigned throw_count;
    TrioSpawn *throw_targets;
    /* scene_trio_motion_react plays sound_code, and holds the sound in sound
     * until it finishes */
    struct SoundEffect *sound;
    int sound_code;
    /* the target query_target finds at the trio's start, or null */
    TargetState *target;
} Trio;

/* trio_motion_steps is indexed by Trio.animation, and scene_enemy_actions by
 * Trio.state */
extern TaskCallback trio_motion_steps[3], scene_enemy_actions[6];

typedef struct {
    float max_speed, acceleration, distance;
} TrioMovement;

/* middle_range and far_range are camera depths. the trio fades from
 * middle_range, and is culled past far_range. turn_limit is the most it turns a
 * tick, in 1/65536 turns. movement[0] is the fall, whose acceleration is
 * gravity, and movement[1] is the run */
typedef struct {
    float middle_range, far_range;
    int turn_limit;
    TrioMovement movement[2];
} TrioSettings;

extern TrioSettings scene_enemy_action_settings;
/* motion_points' targets for every trio: joint 11's origin, then two points on
 * joint 15. the two place and aim the spray. each init_scene_trio sets the two
 * points' offsets to its crew's. the crew set up last thus places every trio's
 * spray */
extern JointPoints *scene_enemy_action_targets;

#define TRIO(task) ((Trio *)(task))

/* throw a pickup of the given type to target, starting at from. both points are
 * copied. the throw flies as a task under the TASK_HUD_ROOT task. when it ends,
 * emit_stage_effect makes the pickup at target. without that task, or for any
 * other type than a throw type, nothing is thrown */
void throw_scene_model(Vec3 *from, Vec3 *target, int type);
void throw_scene_models(Task *);
/* place the spray at joint 15's second point, aimed away from its first. the
 * spray shows while it faces into the trio's target. with no target, it shows
 * while it faces along direction */
void aim_scene_enemy_spray(Task *);
/* call resolve_scene_enemy in TRIO_LEAVE and TRIO_WAIT_FOR_MOTION. the first
 * skater contact before TRIO_THROWN starts the react clip and throws the
 * pickups. it also turns a trio that hasn't turned */
void check_scene_enemy_hits(Task *);
void register_scene_enemy(Task *);
/* settle position on last tick's probe hits, then move the owner there. with
 * ENEMY_HIDDEN set it changes nothing. a still trio only clears ENEMY_OBSTACLE
 * and moves the owner to position, and keeps its hits. a hit whose tag
 * enemy_ignores_hit_tag names is an obstacle, and sets ENEMY_OBSTACLE and the
 * react clip. a first hit that is an obstacle also sets normal, and steps
 * position out along it. the first other hit grounds the trio. with none, it
 * falls by movement[0] */
void resolve_scene_enemy(Task *);
void turn_scene_enemy(Task *);
/* step position along the owner's heading, speeding up toward
 * movement[1].max_speed. on an obstacle it first turns the owner along it, to a
 * random side */
void move_scene_enemy(Task *);
void animate_scene_enemy(Task *);
void init_scene_trio(Task *, void *);
void destroy_scene_trio(Task *);
void update_scene_trio(Task *);
/* the spray and the overlay draw without the trio's matrix. draw_scene_trio
 * pops it before drawing them. it then pushes a copy of the matrix beneath,
 * which the draw pass pops */
void draw_scene_trio(Task *);

void scene_trio_motion_idle(Task *task);
void scene_trio_motion_move(Task *task);
void scene_trio_motion_react(Task *task);
void thrown_model_launch(Task *task);
void thrown_model_fly(Task *task);
void thrown_model_impact(Task *task);

void scene_trio_start(Task *task);
void scene_trio_poll_flags(Task *task);
/* hold the trio where it stands until poll_enemy_trigger triggers or a stop is
 * requested. it then turns the trio and sets it moving. meanwhile
 * update_scene_trio aims its spray */
void scene_trio_try_turn(Task *task);
void scene_trio_turn_and_move(Task *task);
/* delete a leaving trio once it is culled */
void scene_trio_move_or_delete(Task *task);
void scene_trio_wait_for_motion(Task *task);

/* indexed by a throw type less THROW_SPRAY_ONE: the kind of pickup
 * emit_stage_effect makes where the throw lands */
extern int throw_pickup_kinds[4];
extern TaskCallback thrown_model_steps[3];
extern Angles scene_enemy_action_origin;
extern Vec3 love_shockers_spray_offsets[2], poison_jam_spray_offsets[2],
    noise_tanks_spray_offsets[2];

/* create_body takes only the first, a BODY_TRIO capsule, for every crew. it
 * has no child or sibling, so the other two go unread */
extern CollisionModel scene_enemy_action_bodies[3];
extern BoundingSphere scene_enemy_action_bounds;

#endif
