#include "motion/vector.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "enemy/police_bike/police_bike.h"
#include "motion/enemy_reaction.h"
#include "player/player_contact_motion.h"

/* an angle in 1/65536 turns, 10 degrees rounded down. hit_direction_police_bike
 * measures the angle level, between hit->direction and the way to the other
 * body. it returns BIKE_HIT_FRONT below FRONT_ANGLE */
#define FRONT_ANGLE 0x71c

int hit_direction_police_bike(PairHit *hit)
{
    Vec3 delta = police_bike_initial_direction;
    Vec3 cross;
    int angle;

    delta.x = hit->other_position.x - hit->position.x;
    delta.z = hit->other_position.z - hit->position.z;
    cross = hit->direction;
    cross.y = 0;
    angle = angle_between_vectors(&cross, &delta);
    if (angle < FRONT_ANGLE) {
        return BIKE_HIT_FRONT;
    }
    vector_cross(&hit->direction, &delta, &cross);
    if (cross.y < 0) {
        return BIKE_HIT_SIDE_B;
    }
    return BIKE_HIT_SIDE_A;
}

void respond_to_hit_police_bike(PoliceBike *v)
{
    Vec3 delta = police_bike_initial_contact;
    EnemyTask *enemy = v->driver->enemy;
    Hit *hit = v->hits;

    for (; hit; hit = hit->next) {
        PairHit *pair = hit->data;
        if (hit->id == v->ignored_task) {
            continue;
        }
        if (pair->other_part == BODY_VEHICLE_ALT) {
            Vec3 cross;
            delta = enemy_hit_response(pair, 0.5F);
            /* the side of pair->direction the response lies on chooses the
             * state. hit_direction_police_bike's result goes unread */
            vector_cross(&pair->direction, &delta, &cross);
            hit_direction_police_bike(pair);
            if (cross.y < 0) {
                v->selected_state = BIKE_IMPACT_C;
            } else {
                v->selected_state = BIKE_IMPACT_D;
            }
            v->driver->action = BIKE_ENTER_SELECTED;
            break;
        }
        if (pair->other_part == BODY_VEHICLE) {
            PoliceBikeContactStates states = police_bike_contact_states;
            int direction = hit_direction_police_bike(pair);
            v->selected_state = states.state[direction];
            if (!direction) {
                v->driver->action = BIKE_ENTER_IMPACT_A;
                v->ignored_task = hit->id;
                return;
            }
            delta = enemy_hit_response(pair, 0.12F);
            v->driver->action = BIKE_ENTER_SELECTED;
            break;
        }
        if (pair->other_part == BODY_OBSTACLE) {
            v->driver->action = BIKE_ENTER_IMPACT_B;
            enemy->flags |= ENEMY_OBSTACLE;
            delta.x = -pair->direction.x;
            delta.z = -pair->direction.z;
            break;
        }
    }
    if (hit) {
        enemy->speed = game_sqrt(delta.x * delta.x + delta.z * delta.z);
        aim_toward_vector(&enemy->rotation, &delta, ANGLE_HALF_TURN);
        v->ignored_task = hit->id;
    }
}
