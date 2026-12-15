#include "player/player.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/helicopter/helicopter.h"
#include "stages/group.h"

#define PLAYER(v) ((v)->enemy->player)

void advance_helicopter(Helicopter *v)
{
    v->enemy->position.x += v->velocity.x * v->enemy->speed;
    v->enemy->position.y += v->velocity.y * v->enemy->speed;
    v->enemy->position.z += v->velocity.z * v->enemy->speed;
    v->next_position = v->enemy->position;
}

static void adjust_helicopter_speed(Helicopter *v, float distance)
{
    float speed = WAYPOINT_FIELD(v->points, v->index, speed, float);

    if (distance <= v->brake_distance && v->enemy->speed > speed) {
#ifdef NONMATCHING
        if (v->brake_ticks) {
            --v->brake_ticks;
        }
#else
        --v->brake_ticks;
#endif
        v->enemy->speed -= v->movement->speed_step;
        if (v->enemy->speed < speed) {
            v->enemy->speed = speed;
        }
    }
    if (v->enemy->speed < speed) {
        v->enemy->speed += v->movement->acceleration;
        if (v->enemy->speed > speed) {
            v->enemy->speed = speed;
        }
    }
}

int steer_helicopter(Helicopter *v, Vec3 *delta, float distance)
{
    Angles angle;
    int diff;

    if (distance < v->movement->distance) {
        return 1;
    }
    /* @bug angle starts uninitialized. aim_toward_vector leaves it so where
     * delta's x and z are both under 0.1 in size, as for a target straight
     * above or below. v->yaw and both of rotation's steps then read its
     * uninitialized bytes */
    aim_toward_vector(&angle, delta, ANGLE_HALF_TURN);
    v->yaw = angle.y;
    /* @bug diff measures from rotation.x, the pitch, to angle.y, the yaw
     * toward the target. turn_limit therefore tracks that angle, not the yaw
     * left to turn */
    diff = signed_angle_difference(v->enemy->rotation.x, angle.y);
    diff = diff < 0 ? -diff : diff;
    if (v->turn_limit > diff) {
        v->turn_limit = diff;
    } else {
        v->turn_limit = step_angle(v->turn_limit, diff, v->movement->turn_step);
        if (v->turn_limit > v->movement->angle_limit) {
            v->turn_limit = v->movement->angle_limit;
        }
    }
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, angle.x, v->turn_limit);
    v->enemy->rotation.y =
        step_angle(v->enemy->rotation.y, angle.y, v->turn_limit);
    v->enemy->rotation.z = 0;
    return 0;
}

int turn_helicopter(Helicopter *v)
{
    Vec3 delta;
    Angles angle;

    njMemCopy(&angle, &v->enemy->rotation, sizeof(Angles));
    delta = *v->enemy->target;
    njSubVector(&delta, &v->enemy->position);
    aim_toward_vector(&angle, &delta, ANGLE_HALF_TURN);
    v->enemy->rotation.y =
        step_angle(v->enemy->rotation.y, angle.y, v->movement->tilt_step);
    return v->enemy->rotation.y == angle.y;
}

int move_helicopter(Helicopter *v)
{
    int done = 0;
    Vec3 delta = *v->enemy->target;
    float distance;

    njSubVector(&delta, &v->enemy->position);
    distance =
        game_sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    adjust_helicopter_speed(v, distance);
    if (steer_helicopter(v, &delta, distance)) {
        done = 1;
    }
    angles_to_vector(&v->enemy->rotation, &delta);
    v->velocity = delta;
    v->enemy->position.x += delta.x * v->enemy->speed;
    v->enemy->position.y += delta.y * v->enemy->speed;
    v->enemy->position.z += delta.z * v->enemy->speed;
    v->next_position = v->enemy->position;
    bank_helicopter(v);
    return done;
}

void set_helicopter_braking(Helicopter *v)
{
    float target = WAYPOINT_FIELD(v->points, v->index, speed, float);
#ifdef NONMATCHING
    unsigned ticks =
        braking_ticks(v->enemy->speed, target, v->movement->speed_step);
#else
    unsigned ticks = ceil((v->enemy->speed - target) / v->movement->speed_step);
#endif
    v->brake_distance =
        (v->enemy->speed - v->movement->speed_step * 0.5F * (ticks + 1)) *
        (ticks + 1);
    v->brake_ticks = ticks + 1;
}

#pragma opt_common_subs off
#pragma opt_propagation off

/* find the waypoint nearest the skater, passing over WAYPOINT_SPECIAL
 * ones. where index is already that waypoint, set
 * HELICOPTER_AT_NEAREST_POINT. direction then points forward where the
 * helicopter sees the skater under a quarter turn from the next waypoint
 * forward. that next waypoint also passes over WAYPOINT_SPECIAL ones.
 * where index is another waypoint, point direction the shorter way round
 * to the nearest, by summed waypoint distances */
void choose_helicopter_direction(Helicopter *v)
{
    Vec3 player, delta;
    int i = 0;
    EnemyWaypoint *p = v->points;
    int forward, backward;
    int nearest;
    float distance, shortest, ahead, behind;

    while (p->flags & WAYPOINT_SPECIAL) {
        ++p;
        ++i;
    }
    shortest = njDistanceP2P(&PLAYER(v)->position, &p->position);
    nearest = i++;
    ++p;
    for (; i < v->point_count; ++i, ++p) {
        if (!(p->flags & WAYPOINT_SPECIAL)) {
            distance = njDistanceP2P(&PLAYER(v)->position, &p->position);
            if (distance < shortest) {
                shortest = distance;
                nearest = i;
            }
        }
    }
    p = v->points;
    forward = backward = v->index;
    if (forward == nearest) {
#ifdef __MWERKS__
        /* this arm reads what the other does. it keeps forward's byte offset
         * in offset, which the position read reuses, as the original
         * does */
        unsigned offset;
#endif
        do {
            if (++forward >= v->point_count) {
                forward = 0;
            }
#ifdef __MWERKS__
            offset = WAYPOINT_OFFSET(forward);
        } while (*(unsigned short *)((char *)&p->flags + offset) &
                 WAYPOINT_SPECIAL);
        player = PLAYER(v)->position;
        delta = ((EnemyWaypoint *)((char *)p + offset))->position;
#else
        } while (p[forward].flags & WAYPOINT_SPECIAL);
        player = PLAYER(v)->position;
        delta = p[forward].position;
#endif
        njSubVector(&player, &v->enemy->position);
        njSubVector(&delta, &v->enemy->position);
        if (vector_dot(&player, &delta) > 0) {
            v->direction = 1;
        } else {
            v->direction = -1;
        }
        v->enemy->flags |= HELICOPTER_AT_NEAREST_POINT;
    } else {
        ahead = behind = 0;
        for (;;) {
            if (forward != nearest) {
                ahead += WAYPOINT_FIELD(p, forward, distance, float);
                if (++forward >= v->point_count) {
                    forward = 0;
                }
            } else if (ahead <= behind) {
                v->direction = 1;
                break;
            }
            if (backward != nearest) {
                if (--backward < 0) {
                    backward = v->point_count - 1;
                }
                behind += WAYPOINT_FIELD(p, backward, distance, float);
            } else if (behind <= ahead) {
                v->direction = -1;
                break;
            }
        }
    }
}

#pragma opt_propagation on
#pragma opt_common_subs on

void next_helicopter_point(Helicopter *v)
{
    int flags;
    EnemyWaypoint *p = v->points;
    int i;

    flags = WAYPOINT_FIELD(p, v->index, flags, unsigned short);

    if (!(v->enemy->flags &
          (HELICOPTER_LOCK_DIRECTION | ENEMY_STOP_REQUEST | ENEMY_WAIT_PATH))) {
        choose_helicopter_direction(v);
    }
    if (!(v->enemy->flags & HELICOPTER_AT_NEAREST_POINT)) {
        i = v->index;
        do {
            i += v->direction;
            if (i < 0) {
                i = v->point_count - 1;
            } else if (i >= v->point_count) {
                i = 0;
            }
        } while (WAYPOINT_FIELD(p, i, flags, unsigned short) &
                 WAYPOINT_SPECIAL);
        v->index = i;
    }
    /* flags are those of the waypoint at index on entry.
     * WAYPOINT_LOCK_DIRECTION, WAYPOINT_DETAIL and WAYPOINT_AIM set
     * HELICOPTER_LOCK_DIRECTION, HELICOPTER_ALLOW_DETAIL and
     * HELICOPTER_ALLOW_AIM where direction is forward. where it is backward,
     * they clear them. WAYPOINT_REVERSE swaps the two */
    if (flags & WAYPOINT_LOCK_DIRECTION) {
        if (flags & WAYPOINT_REVERSE) {
            if (v->direction > 0) {
                v->enemy->flags &= ~HELICOPTER_LOCK_DIRECTION;
            } else {
                v->enemy->flags |= HELICOPTER_LOCK_DIRECTION;
            }
        } else {
            if (v->direction > 0) {
                v->enemy->flags |= HELICOPTER_LOCK_DIRECTION;
            } else {
                v->enemy->flags &= ~HELICOPTER_LOCK_DIRECTION;
            }
        }
    }
    if (flags & WAYPOINT_DETAIL) {
        if (flags & WAYPOINT_REVERSE) {
            if (v->direction > 0) {
                v->enemy->flags &= ~HELICOPTER_ALLOW_DETAIL;
            } else {
                v->enemy->flags |= HELICOPTER_ALLOW_DETAIL;
            }
        } else {
            if (v->direction > 0) {
                v->enemy->flags |= HELICOPTER_ALLOW_DETAIL;
            } else {
                v->enemy->flags &= ~HELICOPTER_ALLOW_DETAIL;
            }
        }
    }
    if (flags & WAYPOINT_AIM) {
        if (flags & WAYPOINT_REVERSE) {
            if (v->direction > 0) {
                v->enemy->flags &= ~HELICOPTER_ALLOW_AIM;
            } else {
                v->enemy->flags |= HELICOPTER_ALLOW_AIM;
            }
        } else {
            if (v->direction > 0) {
                v->enemy->flags |= HELICOPTER_ALLOW_AIM;
            } else {
                v->enemy->flags &= ~HELICOPTER_ALLOW_AIM;
            }
        }
    }
    i = v->index;
    v->enemy->target = &WAYPOINT_AT(p, i)->position;
    set_helicopter_braking(v);
}

void helicopter_target_points(Helicopter *v, Vec3 *targets)
{
    targets[0] = PLAYER(v)->position;
    njAddVector(&targets[0], &PLAYER(v)->velocity);
    targets[1] = targets[0];
    njAddVector(&targets[1], &PLAYER(v)->velocity);
}

int descend_helicopter(Helicopter *v)
{
    int done = 0;
    Vec3 delta;
    float distance;

    accept_helicopter_ground(v);
    delta = *v->enemy->target;
    njSubVector(&delta, &v->enemy->position);
    delta.y = 0;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    adjust_helicopter_speed(v, distance);
    if (steer_helicopter(v, &delta, distance)) {
        done = 1;
    }
    angles_to_vector(&v->enemy->rotation, &delta);
    v->velocity = delta;
    v->next_position.x += delta.x * v->enemy->speed;
    v->next_position.z += delta.z * v->enemy->speed;
    if (v->enemy->flags & ENEMY_AIRBORNE) {
        v->next_position.y -= v->movement->descent_step;
    }
    probe_helicopter_ground(v);
    return done;
}

int approach_helicopter_landing(Helicopter *v)
{
    Vec3 delta;
    float distance;

    accept_helicopter_contact(v);
    if (v->enemy->flags & HELICOPTER_CONTACT) {
        return 1;
    }
    delta = *v->enemy->target;
    njSubVector(&delta, &v->enemy->position);
    distance =
        game_sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    adjust_helicopter_speed(v, distance);
    if (steer_helicopter(v, &delta, distance)) {
        return 1;
    }
    angles_to_vector(&v->enemy->rotation, &delta);
    v->velocity = delta;
    v->next_position.x += delta.x * v->enemy->speed;
    v->next_position.y += delta.y * v->enemy->speed;
    v->next_position.z += delta.z * v->enemy->speed;
    probe_helicopter_ahead(v);
    bank_helicopter(v);
    return 0;
}

int land_helicopter(Helicopter *v)
{
    accept_helicopter_ground(v);
    if (!(v->enemy->flags & ENEMY_AIRBORNE)) {
        return 1;
    }
    v->next_position.y -= v->movement->descent_step;
    probe_helicopter_landing(v);
    return 0;
}
