#include "timing.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/police_bike/police_bike.h"
#include "collision/contact.h"
#include "motion/aim.h"

/* the bike's lean, rotation.z, follows the yaw it turned since its last
 * update, times a factor. the factor is LEAN_SCALE at a standstill and falls
 * linearly with speed. it reaches 0 at UPRIGHT_SPEED and goes negative past
 * it */
#define UPRIGHT_SPEED KMH(90)
#define LEAN_SCALE 7
/* the most the lean moves in a tick, in 1/65536 turns. it is 3 degrees, rounded
 * down */
#define LEAN_RATE 546

void settle_police_bike(PoliceBike *);

void update_vehicle_ground_police_bike(PoliceBike *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Hit *hit = v->contacts[1].hits;
    Vec3 delta;

    if (enemy->flags & ENEMY_WAIT_PATH) {
        return;
    }
    if (enemy->speed == 0 && enemy->vertical_speed == 0) {
        return;
    }
    if (v->state >= BIKE_IMPACT_A && v->state <= BIKE_TURN_IMPACT_B) {
        settle_police_bike(v);
        return;
    }

    while (hit) {
        if (!enemy_ignores_hit_tag(hit->tag)) {
            break;
        }
        hit = hit->next;
    }
    if (hit) {
        SegmentHit *contact = hit->data;
        v->rear_speed = contact->point.y - v->height;
        v->rear = contact->point;
        v->height = contact->point.y;
    } else {
        v->rear_speed = v->rear.y - v->previous_height;
        v->height += v->rear_speed;
        v->rear_speed -= police_bike_drive.gravity;
        if (v->rear_speed > VEHICLE_MAX_RISE) {
            v->rear_speed = VEHICLE_MAX_RISE;
        }
    }
    v->previous_height = v->rear.y;

    if (v->state == BIKE_POSE_HOLD) {
        v->rotation.x = v->rotation.z = 0;
        return;
    }
    /* the lean changes only while the bike idles, or poses from
     * BIKE_POSE_START on */
    if (v->state == BIKE_IDLE || v->state >= BIKE_POSE_START) {
        float turn = signed_angle_difference(v->previous_heading,
                                             v->driver->enemy->rotation.y);
        turn *= ((UPRIGHT_SPEED - v->driver->enemy->speed) / UPRIGHT_SPEED) *
                LEAN_SCALE;
        v->rotation.z = step_angle(v->rotation.z, turn, LEAN_RATE);
    }
    delta = v->rear;
    njSubVector(&delta, &enemy->position);
    v->rotation.x =
        -game_angle(delta.y, game_sqrt(delta.x * delta.x + delta.z * delta.z));
}

void settle_police_bike(PoliceBike *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Hit *hit = v->contacts[1].hits;
    Vec3 normal;
    Angles angles;

    while (hit) {
        if (!enemy_ignores_hit_tag(hit->tag)) {
            break;
        }
        hit = hit->next;
    }
    if (hit) {
        SegmentHit *contact = hit->data;
        if (enemy->speed == 0) {
            enemy->vertical_speed = 0;
        } else {
            v->rear_speed = contact->point.y - v->height;
        }
        v->rear = contact->point;
        v->height = contact->point.y;
        njPushMatrixEx();
        rotate_y(v->rotation.y);
        transform_vector(&contact->plane.normal, &normal);
        njPopMatrixEx();
        align_to_normal(&angles, &normal);
        v->rotation.x = angles.x;
        v->rotation.z = angles.z;
    } else {
        v->rear.y = v->height;
        v->height += v->rear_speed;
        v->rear_speed -= police_bike_drive.gravity;
        if (v->rear_speed > VEHICLE_MAX_RISE) {
            v->rear_speed = VEHICLE_MAX_RISE;
        }
    }
}
