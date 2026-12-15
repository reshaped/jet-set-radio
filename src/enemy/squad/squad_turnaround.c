#include "timing.h"
#include "player/player.h"
#include "motion/angles.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/squad_member.h"
#include "stages/group.h"

#define GROUP(task) ((SquadGroup *)(task))
#define PLAYER(task) (GROUP(task)->owner->player)

/* a squad eases to 20 km/h to turn around, then pitches through a half loop
 * in 41 ticks. at the end it trades the pitch for a half turn of yaw */
#define TURNAROUND_SPEED (1.85185194F * MOTION_STEP)
#define TURNAROUND_PITCH_STEP 0x333

/* a squad in FORMATION_ADJUST_HEIGHT holds this high over the ground its
 * segment finds toward the skater's height. where it finds none, the squad
 * holds this high over the skater */
#define GROUND_CLEARANCE 15.0F

void squad_group_turnaround(Task *task)
{
    ChainPoint *member;

    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_LOWERED)) {
            break;
        }
        GROUP(task)->owner->rotation.x = GROUP(task)->owner->rotation.z = 0;
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (GROUP(task)->owner->speed < TURNAROUND_SPEED) {
            GROUP(task)->owner->speed += GROUP(task)->movement->acceleration;
            if (GROUP(task)->owner->speed >= TURNAROUND_SPEED) {
                GROUP(task)->owner->speed = TURNAROUND_SPEED;
                ++GROUP(task)->phase;
            }
        } else if (GROUP(task)->owner->speed > TURNAROUND_SPEED) {
            GROUP(task)->owner->speed -= GROUP(task)->movement->deceleration;
            if (GROUP(task)->owner->speed <= TURNAROUND_SPEED) {
                GROUP(task)->owner->speed = TURNAROUND_SPEED;
                ++GROUP(task)->phase;
            }
        } else {
            ++GROUP(task)->phase;
        }
        move_squad_forward(task);
        break;
    case 2:
        for (member = GROUP(task)->owner->chain; member;
             member = member->next) {
            member->flags |= STANCE_RESET_REQUEST;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 3:
        GROUP(task)->owner->rotation.x += TURNAROUND_PITCH_STEP;
        move_squad_forward(task);
        if (GROUP(task)->owner->rotation.x >= ANGLE_HALF_TURN) {
            GROUP(task)->owner->rotation.x = ANGLE_HALF_TURN;
            ++GROUP(task)->phase;
        }
        break;
    case 4:
        GROUP(task)->owner->rotation.y += ANGLE_HALF_TURN;
        GROUP(task)->owner->rotation.z = 0;
        GROUP(task)->owner->rotation.x = 0;
        GROUP(task)->state = FORMATION_SELECT_ACTION;
        GROUP(task)->previous_route_step = GROUP(task)->route_step;
        break;
    }
}

void squad_group_adjust_height(Task *task)
{
    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_RAISED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (GROUP(task)->owner->flags & FORMATION_ALLOW_ATTACK) {
            GROUP(task)->owner->flags |= ENEMY_ATTACK_REQUEST;
        }
        ++GROUP(task)->phase;
        GROUP(task)->ground = GROUP(task)->owner->position;
        GROUP(task)->ground.y = PLAYER(task)->position.y;
        GROUP(task)->owner->speed = GROUP(task)->movement->approach_speed;
        check_squad_ground(task);
        break;
    case 2:
        read_squad_ground(task);
        move_squad_to_height(task, GROUP(task)->ground.y + GROUND_CLEARANCE);
        GROUP(task)->ground.y = PLAYER(task)->position.y;
        check_squad_ground(task);
        if (!squad_player_in_range(task)) {
            GROUP(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
            ++GROUP(task)->phase;
        }
        break;
    case 3:
        if (move_squad_to_height(
                task, SQUAD_POINT(GROUP(task), GROUP(task)->previous_waypoint,
                                  position.y, float))) {
            GROUP(task)->state = FORMATION_SELECT_ACTION;
        }
        break;
    }
}
