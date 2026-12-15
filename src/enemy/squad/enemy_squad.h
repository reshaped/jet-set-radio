#ifndef JGR_ENEMY_SQUAD_H
#define JGR_ENEMY_SQUAD_H

#include "player/player.h"
#include "enemy/enemy_group.h"
#include "sound/playback.h"
#include "stages/group.h"
#include "enemy/enemy_movement.h"

enum {
    SQUAD_HEAD_ON = 0x800,
    SQUAD_TIMED_BRAKE = 0x10000,
    SQUAD_ATTACK_ACTIVE = 0x20000,
    /* on a member this bit is MEMBER_CULLED, which its draw sets while it
     * culls the member. a leaving squad departs once every member has it */
    SQUAD_MEMBER_CULLED = 0x40000
};

enum AttackState {
    ATTACK_PREPARE,
    ATTACK_WAIT_FOR_TURN,
    ATTACK_DISPATCH,
    ATTACK_WAIT_FOR_MEMBERS,
    ATTACK_WAIT_FOR_CLEAR
};

typedef struct {
    Task task;
    EnemyTask *enemy;
    int state, previous, ticks;
    EnemyMovement *movement;
    Vec3 next_position;
    int angle;
    Vec3 normal, direction;
    float step;
    Vec3 last;
    Segment *segment;
    Hit *hits;
    SoundEffect *sound, *attack;
} SquadTask;

typedef struct {
    Task task;
    EnemyTask *enemy;
    int state, ticks;
    ChainPoint *member;
    EnemyTiming *timing;
    Vec3 previous, older; /* the skater's position one and two ticks ago */
    SoundEffect *sound;
} EnemyAttack;

/* the SquadTask moves the formation along the route. the EnemyAttack sends
 * the members at the skater one at a time */
void init_enemy_squad(Task *);
void destroy_enemy_squad(Task *);
void update_enemy_squad(Task *);
void init_squad_attack(Task *);
void destroy_squad_attack(Task *);
void update_squad_attack(Task *);

#define SQUAD(t) ((SquadTask *)(t))
#define PLAYER_POSITION(s) (((s)->enemy->player)->position)

/* SquadTask states, which index enemy_squad_states */
enum {
    SQUAD_START,
    SQUAD_WAIT,
    SQUAD_DELAY,
    SQUAD_PLAN,
    SQUAD_FOLLOW,
    SQUAD_APPROACH,
    SQUAD_RETURN,
    SQUAD_ATTACK,
    SQUAD_RECOVER,
    SQUAD_PAUSE,
    SQUAD_STOP,
    SQUAD_LEAVE,
    SQUAD_SIGNAL
};

/* step next_position toward the path's current point. it returns 0 at the
 * path's end, or once its one remaining point is not a crossing. it returns 1
 * otherwise */
int follow_squad_path(Task *);
/* adjust the squad's speed, then step next_position toward enemy->target. it
 * returns the distance to the target less the step. for a step off the region
 * map, it leaves next_position as it was, turns the squad and returns -1 */
float move_squad_to_target(Task *);
void return_squad_to_region(Task *);
/* find another leaderless squad of this one's type, in its region, that is
 * following the route. whichever of the two is farther from the skater becomes
 * a follower. the follower joins the end of the other's chain of followers. the
 * squad passed must have no leader */
void choose_squad_target(Task *);
void resolve_squad_ground(Task *);
void register_squad_ground_segment(Task *);
void adjust_squad_speed(Task *, float);
void pause_squad(Task *);
int mark_squad_head_on(Task *);

#endif
