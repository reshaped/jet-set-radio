#include "timing.h"
#include "stages/stage_targets.h"
#include "enemy/squad/enemy_squads.h"
#include "motion/angles.h"
#include "enemy/squad/squad_member.h"
#include "motion/enemy_reaction.h"

#define GROUP(task) ((SquadGroup *)(task))
#define TARGET(task) (GROUP(task)->owner->group_target)

/* ticks a landed squad holds before it turns back to its route. it holds
 * LANDED_TARGET_HOLD at a stage target that has progress or is complete, and
 * LANDED_HOLD elsewhere. completed_hold replaces either once
 * owner->group_target completes */
#define LANDED_HOLD (2 * GAME_TICKS_PER_SECOND)
#define LANDED_TARGET_HOLD (7 * GAME_TICKS_PER_SECOND)

void squad_group_track_target(Task *task)
{
    ChainPoint *member;
    TargetState *target;
    int waypoint;

    if (TARGET(task) && TARGET(task)->completed &&
        !(GROUP(task)->owner->flags & ENEMY_TARGET_COMPLETE)) {
        GROUP(task)->owner->flags |=
            (ENEMY_TARGET_COMPLETE | ENEMY_TARGET_SIGNAL);
    }

    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_RAISED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        for (member = GROUP(task)->owner->chain; member;
             member = member->next) {
            member->flags |= STANCE_TURN_REQUEST;
        }
        GROUP(task)->owner->speed = GROUP(task)->movement->approach_speed;
        GROUP(task)->ground = GROUP(task)->owner->position;
        GROUP(task)->ground.y = GROUP(task)->owner->position.y -
                                GROUP(task)->movement->approach_speed;
        check_squad_ground(task);
        query_target(&GROUP(task)->owner->position, &GROUP(task)->target);
        ++GROUP(task)->phase;
        break;
    case 2:
        target = GROUP(task)->target;
        read_squad_ground(task);
        GROUP(task)->owner->position = GROUP(task)->ground;
        GROUP(task)->ground.y -= GROUP(task)->movement->approach_speed;
        query_target(&GROUP(task)->owner->position, &GROUP(task)->target);
        if (!(GROUP(task)->owner->flags & ENEMY_AIRBORNE)) {
            waypoint = GROUP(task)->previous_waypoint;
            GROUP(task)->previous_waypoint = GROUP(task)->waypoint;
            GROUP(task)->waypoint = waypoint;
            GROUP(task)->owner->target = &SQUAD_POINT(
                GROUP(task), GROUP(task)->waypoint, position, Vec3);
            GROUP(task)->target_yaw = GROUP(task)->owner->rotation.y;
            face_effect_target(target, &GROUP(task)->target_yaw,
                               &GROUP(task)->owner->position);
            if (effect_target_started(target)) {
                GROUP(task)->ticks = LANDED_TARGET_HOLD;
            } else {
                GROUP(task)->ticks = LANDED_HOLD;
            }
            ++GROUP(task)->phase;
        } else {
            check_squad_ground(task);
        }
        break;
    case 3:
        GROUP(task)->owner->rotation.y =
            step_angle(GROUP(task)->owner->rotation.y, GROUP(task)->target_yaw,
                       GROUP(task)->movement->turn_step);
        if (GROUP(task)->owner->flags & ENEMY_TARGET_SIGNAL) {
            member = GROUP(task)->owner->chain;
            GROUP(task)->ticks = GROUP(task)->movement->completed_hold;
            GROUP(task)->owner->flags &= ~ENEMY_TARGET_SIGNAL;
            for (; member; member = member->next) {
                member->flags |= ENEMY_TARGET_COMPLETE;
            }
        }
        if ((int)--GROUP(task)->ticks <= 0) {
            ChainPoint *member;
            for (member = GROUP(task)->owner->chain; member;
                 member = member->next) {
                member->flags &= ~ENEMY_TARGET_COMPLETE;
            }
            ++GROUP(task)->phase;
        }
        break;
    case 4:
        if (face_squad_route(task)) {
            ChainPoint *member;
            for (member = GROUP(task)->owner->chain; member;
                 member = member->next) {
                member->flags |= STANCE_LOWER_REQUEST;
            }
            GROUP(task)->state = FORMATION_FOLLOW_ROUTE;
            GROUP(task)->owner->speed = SQUAD_LOWERED_SPEED;
            GROUP(task)->owner->flags &= ~FORMATION_RAISED;
            GROUP(task)->owner->flags |= FORMATION_LOWERED;
        }
        break;
    }
}
