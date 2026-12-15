/* the car's pitch and roll follow its position and its two rear points. each
 * rear point has a probe of its own, so the car can roll */
#include "timing.h"
#include "enemy/enemy_groups.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/patrol_car/patrol_car.h"
#include "collision/contact.h"

void settle_patrol_car(PatrolCar *v);

#pragma opt_common_subs off

void update_vehicle_ground_patrol_car(PatrolCar *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Angles angle = patrol_car_initial_point;
    Vec3 direction, local;
    Hit *hit;
    SegmentHit *contact;
    int turning = 0;
    unsigned state;

    if (v->driver->enemy->flags & ENEMY_WAIT_PATH) {
        return;
    }
    if ((enemy->flags & VEHICLE_ACTION_COMPLETE) &&
        !(enemy->flags & VEHICLE_REAR_GROUNDED)) {
        settle_patrol_car(v);
        return;
    }
    if (enemy->speed == 0 && enemy->vertical_speed == 0) {
        return;
    }
    state = v->state;
    if (state == CAR_LIFT) {
        v->rotation.x = v->rotation.z = 0;
        return;
    }
    if (state >= CAR_BRAKE && state <= CAR_TURNED_B) {
        v->rear_speed[0] = v->rear_speed[1] = 0;
        return;
    }
    if (state == CAR_BEGIN_TURN_A || state == CAR_BEGIN_TURN_B ||
        state == CAR_FINISH_TURN_A || state == CAR_FINISH_TURN_B ||
        state == CAR_BLEND_TURN_A || state == CAR_BLEND_TURN_B) {
        turning = 1;
    }

    hit = v->contacts[1].hits;
    while (hit && hit->id == v->task.id) {
        hit = hit->next;
    }
    if (hit) {
        contact = hit->data;
        v->rear_speed[0] = contact->point.y - v->height[0];
        v->rear[0].y = contact->point.y;
        v->height[0] = contact->point.y;
    } else if (!turning) {
        v->rear_speed[0] = v->rear[0].y - v->previous_height[0];
        v->height[0] += v->rear_speed[0];
        v->rear_speed[0] -= patrol_car_drive.gravity;
        if (v->rear_speed[0] > VEHICLE_MAX_RISE) {
            v->rear_speed[0] = VEHICLE_MAX_RISE;
        }
    }
    v->previous_height[0] = v->rear[0].y;

    hit = v->contacts[2].hits;
    while (hit && hit->id == v->task.id) {
        hit = hit->next;
    }
    if (hit) {
        contact = hit->data;
        v->rear_speed[1] = contact->point.y - v->height[1];
        v->rear[1].y = contact->point.y;
        v->height[1] = contact->point.y;
    } else if (!turning) {
        v->rear_speed[1] = v->rear[1].y - v->previous_height[1];
        v->height[1] += v->rear_speed[1];
        v->rear_speed[1] -= patrol_car_drive.gravity;
        if (v->rear_speed[1] > VEHICLE_MAX_RISE) {
            v->rear_speed[1] = VEHICLE_MAX_RISE;
        }
    }
    v->previous_height[1] = v->rear[1].y;

    if (turning) {
        direction = enemy->position;
        if (v->rear[0].y < v->rear[1].y) {
            njSubVector(&direction, &v->rear[0]);
        } else {
            njSubVector(&direction, &v->rear[1]);
        }
    } else {
        direction.x = enemy->position.x - (v->rear[1].x + v->rear[0].x) * 0.5F;
        direction.y = enemy->position.y - (v->rear[1].y + v->rear[0].y) * 0.5F;
        direction.z = enemy->position.z - (v->rear[1].z + v->rear[0].z) * 0.5F;
    }
    aim_toward_vector(&angle, &direction, ANGLE_HALF_TURN);
    v->rotation.x = angle.x;
    if (!turning) {
        direction = v->rear[0];
        njSubVector(&direction, &v->rear[1]);
        njPushMatrixEx();
        rotate_x(angle.x);
        rotate_y(-angle.y);
        transform_vector(&direction, &local);
        njPopMatrixEx();
        aim_toward_vector(&angle, &local, ANGLE_HALF_TURN);
        v->rotation.z = angle.x;
    }
}

void settle_patrol_car(PatrolCar *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Angles angle = patrol_car_initial_offset;
    Vec3 direction, local;
    Hit *hit;
    SegmentHit *contact;
    int grounded = 0;

    hit = v->contacts[1].hits;
    while (hit && hit->id == v->task.id) {
        hit = hit->next;
    }
    if (hit) {
        contact = hit->data;
        v->rear_speed[0] = contact->point.y - v->height[0];
        v->rear[0].y = contact->point.y;
        v->height[0] = contact->point.y;
        grounded |= REAR_0_GROUNDED;
    } else {
        v->rear[0].y = v->height[0];
        v->height[0] += v->rear_speed[0];
        v->rear_speed[0] -= patrol_car_drive.gravity;
    }

    hit = v->contacts[2].hits;
    while (hit && hit->id == v->task.id) {
        hit = hit->next;
    }
    if (hit) {
        contact = hit->data;
        v->rear_speed[1] = contact->point.y - v->height[1];
        v->rear[1].y = contact->point.y;
        v->height[1] = contact->point.y;
        grounded |= REAR_1_GROUNDED;
    } else {
        v->rear[1].y = v->height[1];
        v->height[1] += v->rear_speed[1];
        v->rear_speed[1] -= patrol_car_drive.gravity;
    }

    direction.x = enemy->position.x - (v->rear[0].x + v->rear[1].x) * 0.5F;
    direction.y = enemy->position.y - (v->rear[0].y + v->rear[1].y) * 0.5F;
    direction.z = enemy->position.z - (v->rear[0].z + v->rear[1].z) * 0.5F;
    aim_toward_vector(&angle, &direction, ANGLE_HALF_TURN);
    v->rotation.x = angle.x;
    direction = v->rear[0];
    njSubVector(&direction, &v->rear[1]);
    njPushMatrixEx();
    rotate_x(angle.x);
    rotate_y(-angle.y);
    transform_vector(&direction, &local);
    njPopMatrixEx();
    aim_toward_vector(&angle, &local, ANGLE_HALF_TURN);
    v->rotation.z = angle.x;
    /* a hit below either rear point ends the settling */
    if (grounded & REAR_GROUNDED_MASK) {
        enemy->flags |= VEHICLE_REAR_GROUNDED;
    }
}
