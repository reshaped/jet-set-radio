#include "timing.h"
#include "player/player.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/helicopter/helicopter.h"
#include "stages/group.h"

#define PLAYER(v) ((v)->enemy->player)

/* a turn banks the helicopter less the nearer its speed comes to this.
 * beyond this speed, a turn banks it the other way. at 30 ticks a second
 * this is KMH(50). under JGR_PAL50 it is the next float above KMH(50) */
#define NO_BANK_SPEED (4.6296296F * MOTION_STEP)

/* a bank to the positive side stops at this, 45 degrees. a bank to the negative
 * side has no limit */
#define MAX_BANK 0x2000

int helicopter_player_ahead(Helicopter *v)
{
    Vec3 delta = PLAYER(v)->position;

    njSubVector(&delta, &v->enemy->position);
    return vector_dot(&delta, &v->velocity) > 0;
}

/* step tilt by at most movement->tilt_step toward a bank. the bank grows
 * with the yaw change since the last call. rotation.z takes the new tilt */
void bank_helicopter(Helicopter *v)
{
    int turn = signed_angle_difference(v->previous_yaw, v->enemy->rotation.y);
    int bank;
#ifdef NONMATCHING
    if (!v->movement->angle_limit) {
        v->previous_yaw = v->enemy->rotation.y;
        return;
    }
#endif
    /* at a standstill, a yaw change of angle_limit banks 8192 angle units,
     * 45 degrees */
    bank = (8192.0F / v->movement->angle_limit) *
           ((NO_BANK_SPEED - v->enemy->speed) / NO_BANK_SPEED) * turn;

    if (bank >= MAX_BANK) {
        bank = MAX_BANK;
    }
    v->tilt = step_angle(v->tilt, bank, v->movement->tilt_step);
    v->enemy->rotation.z = v->tilt;
    v->previous_yaw = v->enemy->rotation.y;
}

void find_helicopter_stop(Helicopter *v)
{
    unsigned i;
    int forward;
    int backward;
    EnemyWaypoint *p;
    int previous;
    float ahead, behind;

    forward = backward = v->index;
    ahead = behind = 0;
    for (i = 0; i < v->point_count; ++i) {
        p = v->points;
        if (WAYPOINT_FIELD(p, forward, flags, unsigned short) & WAYPOINT_STOP) {
            if (ahead <= behind) {
                v->stop_index = forward;
                v->direction = 1;
                break;
            }
        } else {
            ahead += WAYPOINT_FIELD(p, forward, distance, float);
            if (++forward >= v->point_count) {
                forward = 0;
            }
        }
        if (WAYPOINT_FIELD(p, backward, flags, unsigned short) &
            WAYPOINT_STOP) {
            if (behind <= ahead) {
                v->stop_index = backward;
                v->direction = -1;
                break;
            }
        } else {
            if (--backward < 0) {
                backward = v->point_count - 1;
            }
            if (WAYPOINT_FIELD(p, backward, flags, unsigned short) &
                WAYPOINT_STOP) {
                previous = backward;
                if (--previous < 0) {
                    previous = v->point_count - 1;
                }
                behind += WAYPOINT_FIELD(v->points, previous, distance, float);
            } else {
                behind += WAYPOINT_FIELD(p, backward, distance, float);
            }
        }
    }
}

#pragma opt_common_subs off
#pragma opt_propagation off

void next_helicopter_stop(Helicopter *v)
{
    EnemyWaypoint *p = v->points;
    int i = v->index;
    int next = i + 1;

    if (next >= v->point_count) {
        next = 0;
    }
    if (WAYPOINT_FIELD(p, next, flags, unsigned short) & WAYPOINT_STOP) {
        v->enemy->flags |= HELICOPTER_STOP_AHEAD;
        v->index = next;
    } else {
#ifdef NONMATCHING
        int remaining = v->point_count;
        if (remaining > 0) {
            do {
                i += v->direction;
                if (i < 0) {
                    i = v->point_count - 1;
                } else if (i >= v->point_count) {
                    i = 0;
                }
            } while ((WAYPOINT_FIELD(p, i, flags, unsigned short) &
                      WAYPOINT_SPECIAL) &&
                     --remaining > 0);
            v->index = i;
        }
#else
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
#endif
    }
    i = v->index;
    v->enemy->target = &WAYPOINT_AT(p, i)->position;
    set_helicopter_braking(v);
}
