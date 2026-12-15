/* the guard's group. setup_enemy_guard creates it for an ENEMY_STRONGMAN
 * spawn, with a chain of one GuardMember. the group plans the route and the
 * attack, and the member turns and strikes */
#ifndef JGR_ENEMY_GUARD_H
#define JGR_ENEMY_GUARD_H

#include "enemy/squad/enemy_squad.h"

/* enemy_guard_states' indices */
enum {
    GUARD_START,
    GUARD_WAIT,
    GUARD_PLAN,
    GUARD_FOLLOW,
    GUARD_APPROACH,
    GUARD_ATTACK,
    GUARD_RECOVER,
    GUARD_PAUSE,
    GUARD_STOP,
    GUARD_LEAVE,
    GUARD_STATE_COUNT
};

/* the creator sets enemy and movement before the first update:
 * init_enemy_guard, which create_task runs, reads neither */
void init_enemy_guard(Task *);
void destroy_enemy_guard(Task *);
/* before the state runs, ENEMY_STOP_REQUEST sets GUARD_STOP, and then
 * ENEMY_ATTACK_REQUEST sets GUARD_ATTACK. a stop request therefore waits
 * until the attack request clears. the group passes ENEMY_STOP_REQUEST and
 * ENEMY_DEPARTED on to each member */
void update_enemy_guard(Task *);
/* step next_position at enemy->speed toward the path's point, turning at
 * most movement->angle_limit. the guard reaches the point once it lies
 * within enemy->speed in xz. reaching it sets enemy->region to the node's
 * index and moves enemy->path on. enemy->speed drops to 0 if the new node
 * is the path's end, whose index is below 0. it returns 0 without a step
 * where enemy->path is already the end. it also returns 0 where the new
 * node's is_crossing is 0 and its next is the end, and 1 otherwise */
int follow_guard_path(Task *);
/* step next_position toward *enemy->target, turning at most
 * movement->angle_limit, at an enemy->speed this sets first. it returns the
 * xz distance to the target before the step, less that speed. it returns -1
 * where no region holds the stepped position. next_position and
 * enemy->region then stay, and enemy->rotation.y takes the new heading */
float move_guard_to_target(Task *);

/* register_guard_ground_segment registers a ground probe from position to
 * next_position while the guard moves. the next tick's resolve_guard_ground
 * fits next_position to the probe's hits and moves position there */
void resolve_guard_ground(Task *);
void register_guard_ground_segment(Task *);
/* accelerate enemy->speed by movement->acceleration, up to the speed
 * passed. a guard never has a leader, so the arms for one, here and in
 * move_guard_to_target, never run. only choose_squad_target sets a leader,
 * pairing a squad with groups of its own type. every ENEMY_STRONGMAN group
 * is a guard */
void adjust_guard_speed(Task *, float);
/* once enemy->timer reaches movement->timeout, set SQUAD_TIMED_BRAKE on the
 * group and each member, and enter GUARD_PAUSE. enemy_guard_pause brakes
 * for movement->wait_ticks + 1 ticks. it then clears the group's flag and
 * returns to the state the guard left */
void pause_guard_on_timeout(Task *);

extern TaskCallback enemy_guard_states[GUARD_STATE_COUNT];

void enemy_guard_start(Task *);
/* clear ENEMY_HIDDEN once no member lies in the camera's view within
 * movement->far_range. then, once poll_enemy_trigger passes, clear
 * ENEMY_WAIT_PATH and enter GUARD_PLAN */
void enemy_guard_wait(Task *);
/* enter GUARD_APPROACH where the guard shares the skater's region, and
 * GUARD_FOLLOW elsewhere. while the skater or the guard lies in no region,
 * slow the guard instead */
void enemy_guard_plan(Task *);
/* start the attack once player_region is 0 or more and
 * enemy_can_target_player and poll_enemy_trigger pass */
void enemy_guard_follow(Task *);
/* start the attack once enemy_can_target_player and poll_enemy_trigger
 * pass */
void enemy_guard_approach(Task *);

/* enemy_guard_attack sets SQUAD_ATTACK_ACTIVE until ENEMY_ATTACK_REQUEST
 * clears. the member clears it when its attack clip ends.
 * enemy_guard_recover then returns the group to GUARD_PLAN */
void enemy_guard_attack(Task *);
void enemy_guard_recover(Task *);
void enemy_guard_pause(Task *);

/* enemy_guard_stop departs at once while ENEMY_HIDDEN is set, or where
 * build_enemy_patrol_in_range returns 0 for movement->far_range. otherwise it
 * clears ENEMY_STOP_REQUEST. enemy_guard_leave then follows the path at up
 * to twice movement->speed. the guard departs once every member is culled
 * or the path ends */
void enemy_guard_stop(Task *);
void enemy_guard_leave(Task *);

#endif
