#ifndef JGR_FIRE_SQUAD_H
#define JGR_FIRE_SQUAD_H

#include "enemy/squad/relay.h"
#include "enemy/squad/enemy_member.h"

/* fire_squad_actions' indices. FIRE_WAIT and FIRE_APPROACH must equal
 * MEMBER_WAIT and MEMBER_MOVE, the states member_action_start and
 * COMMON_ACTIONS set */
enum FireAction {
    FIRE_WAIT = 1,
    FIRE_WAKE = 2,
    FIRE_APPROACH = 3,
    FIRE_TURN = 4,
    FIRE_TRACK_TARGET = 5,
    FIRE_RESUME = 19,
    FIRE_CHOOSE_TARGET = 20,
    FIRE_END_TURN = 21,
    FIRE_RECOVER = 22,
    /* a member stops here on ENEMY_TARGET_COMPLETE, and approaches again
     * once the flag clears */
    FIRE_STAND = 23
};

/* fire_squad_motion_steps' indices past SQUAD_MOTION_STEPS */
enum FireAnimation {
    FIRE_ANIM_WINDUP = 20,
    FIRE_ANIM_TRAIL = 21,
    FIRE_ANIM_FINISH_TRAIL = 22,
    FIRE_ANIM_LOOP = 23
};

/* fire_squad_motions' clips, which fire_squad_fast_motions holds at the
 * same indices */
#define FIRE_CLIP_LOOP 3
#define FIRE_CLIP_WINDUP 25
#define FIRE_CLIP_TRAIL 26
#define FIRE_CLIP_FINISH_TRAIL 27
#define FIRE_CLIP_PITCH_DOWN 28
#define FIRE_CLIP_YAW_NEGATIVE 29
#define FIRE_CLIP_YAW_POSITIVE 30
#define FIRE_CLIP_PITCH_UP 31

typedef struct FireSquadTrail FireSquadTrail;

/* position is where a trail starts, and target is a point it aims through.
 * the trail retracts once its ticks reach duration */
typedef struct {
    Vec3 *position, *target;
    int duration;
} FireSquadSource;

/* a member aims from this height above its position */
#define FIRE_AIM_HEIGHT 10

typedef struct {
    EnemyMember member;
    FireSquadSource source;
    FireSquadTrail *trail;
    int pitch, target_yaw, yaw;
    /* history indexes the enemy_player_history sample the next aim reads.
     * sequence counts the fire_squad_targets aimed at in a row, and target
     * is the current one's index. fast is 1 for ENEMY_FLAME_ALT and 0 for
     * ENEMY_FLAME */
    signed char history, sequence, target, fast;
    /* joint 9's two sample points, which source names */
    Vec3 points[2];
} FireSquadMember;

#define FIRE_SQUAD_MEMBER(task) ((FireSquadMember *)(task))

/* layer a pitch clip over the member's motion, at a frame in proportion to
 * pitch. the up clip reaches its last frame at a quarter turn, the down
 * clip at an eighth. a pitch of 0 leaves the motion as it is */
void apply_fire_squad_member_pitch(Task *task);
/* step yaw toward target_yaw. then layer a yaw clip over the member's
 * motion, at a frame in proportion to yaw. either clip reaches its last
 * frame at a quarter turn. a yaw of 0 leaves the motion as it is */
void apply_fire_squad_member_yaw(Task *task);
/* arg is the spawn's type, ENEMY_FLAME or ENEMY_FLAME_ALT */
void init_fire_squad_member(Task *task, void *arg);
/* the member's register_collision callback. it samples joint 9 into points
 * after layering the aim clips its state calls for. source names those
 * points, so the trail follows the aim */
void register_fire_squad_member_collision(Task *task);
/* an ENEMY_FLAME_ALT member's before_draw. it draws the group's target
 * model in the member's pose while draw_target_effect returns nonzero */
void draw_fire_squad_member_target(Task *task);
/* the trail reads source and the points it names every tick, so they must
 * outlive it. it takes fire_squad_fast_rates when fast is 1, and
 * fire_squad_rates otherwise */
FireSquadTrail *
create_fire_squad_member_trail(Task *task, FireSquadSource *source, int fast);

/* a point a member aims a trail at, and the trail's duration in ticks.
 * position is relative to the member, in a frame turned a half turn from
 * its yaw */
typedef struct {
    Vec3 position;
    int duration;
} FireSquadTarget;

/* fire_squad_targets' length */
#define FIRE_SQUAD_TARGETS 4

extern TaskCallback fire_squad_motion_steps[];
extern BoundingSphere fire_squad_bounds;
extern Vec3 *fire_squad_formations[];
extern EnemyMovement fire_squad_movement;
extern RelayTiming fire_squad_timing;
extern EnemyMovement fire_squad_fast_movement;
extern RelayTiming fire_squad_fast_timing;
/* joint 9's two sample points. register_fire_squad_member_collision points
 * dst at a member's own points before it samples them */
extern JointPoints *fire_squad_joint_targets;
extern FireSquadTarget fire_squad_targets[];
extern TaskCallback fire_squad_actions[];
extern Angles fire_squad_initial_angles, fire_squad_target_angles;
/* sample i's billboard and body are sized scales[i] * (i + 1) * rates[1].
 * it steps at speeds[i] times the same factor. rates[0] is never read */
extern float fire_squad_rates[], fire_squad_fast_rates[];

/* init_fire_squad_member_trail makes every sample's body from this one
 * model */
extern CollisionModel fire_squad_sphere_model;
/* the step update_fire_squad_member_trail runs for each FireTrailState */
extern TaskCallback fire_squad_states[];

#endif
