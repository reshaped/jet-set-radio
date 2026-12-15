#include "motion/vector.h"
#include "motion/angles.h"
#include "enemy/enemy_groups.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "enemy/patrol_car/patrol_car.h"
#include "motion/enemy_reaction.h"
#include "player/player_contact_motion.h"

int hit_direction_patrol_car(PairHit *hit)
{
    Vec3 delta = patrol_car_initial_direction;
    Vec3 cross;
    int angle;

    delta.x = hit->other_position.x - hit->position.x;
    delta.z = hit->other_position.z - hit->position.z;
    angle = angle_between_vectors(&hit->direction, &delta);
    if (angle < CAR_FRONT_ANGLE) {
        return VEHICLE_FRONT;
    }
    if (angle > CAR_REAR_ANGLE) {
        return VEHICLE_REAR;
    }
    vector_cross(&hit->direction, &delta, &cross);
    if (cross.y < 0) {
        return VEHICLE_SIDE_B;
    }
    return VEHICLE_SIDE_A;
}

void respond_to_hit_patrol_car(PatrolCar *v)
{
    Vec3 delta = patrol_car_initial_contact;
    EnemyTask *enemy = v->driver->enemy;
    Hit *hit = v->hits;

    for (; hit; hit = hit->next) {
        PairHit *pair = hit->data;
        if (hit->id == v->ignored_task) {
            continue;
        }
        if (pair->other_part == BODY_VEHICLE) {
            int direction;
            delta = enemy_hit_response(pair, 0.5F);
            direction = hit_direction_patrol_car(pair);
            if (v->state == CAR_BEGIN_TURN_B || v->state == CAR_BEGIN_TURN_A) {
                switch (direction) {
                case VEHICLE_FRONT:
                    v->selected_state = CAR_FINISH_TURN_A;
                    break;
                case VEHICLE_REAR:
                    v->selected_state = CAR_FINISH_TURN_B;
                    break;
                case VEHICLE_SIDE_A:
                    v->selected_state = CAR_TURNED_B;
                    break;
                case VEHICLE_SIDE_B:
                    v->selected_state = CAR_TURNED_A;
                    break;
                }
            } else {
                switch (direction) {
                case VEHICLE_FRONT:
                case VEHICLE_REAR:
                    v->selected_state = CAR_IMPACT;
                    break;
                case VEHICLE_SIDE_A:
                    v->selected_state = CAR_DETAIL_B;
                    break;
                case VEHICLE_SIDE_B:
                    v->selected_state = CAR_DETAIL_A;
                    break;
                }
            }
            v->driver->action = CAR_ENTER_SELECTED;
            break;
        }
        if (pair->other_part == BODY_VEHICLE_ALT) {
            delta = enemy_hit_response(pair, 0.88F);
            break;
        }
        if (pair->other_part == BODY_OBSTACLE) {
            v->driver->action = CAR_ENTER_IMPACT;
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
