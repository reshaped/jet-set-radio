#pragma opt_common_subs off
#include "runtime.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "system/member_offset.h"
#include "enemy/tank/group.h"
#include "enemy/enemy_sound_slots.h"
#include "collision/contact.h"

/* corners 0 and 1 lie 18.5 ahead of the tank's origin. corners 2 and 3 lie
 * 20.3 behind it. weighing each front corner FRONT_WEIGHT and each rear one
 * REAR_WEIGHT gives a point level with the origin. a front corner and a rear
 * one take twice those, SIDE_FRONT_WEIGHT and SIDE_REAR_WEIGHT */
#define FRONT_WEIGHT 0.262F
#define REAR_WEIGHT 0.238F
#define SIDE_FRONT_WEIGHT 0.524F
#define SIDE_REAR_WEIGHT 0.476F

#define CORNER_Z(e, i, offset)                                                 \
    (*(float *)((char *)(e) + ((offset) = MEMBER_OFFSET(Tank, corners[i].z))))

void read_tank_contacts(Tank *tank)
{
    Vec3 direction, local;
    Angles angles;
    Vec3 *target, *first_corner, *second_corner;
    int front_z, rear_z;
    unsigned i;
    float left, right, rear_height;
    Hit *hit;
    SegmentHit *contact;

    if (tank->point.flags & (ENEMY_WAIT_PATH | ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (tank->point.speed == 0) {
        tank->point.position = tank->center;
        return;
    }

    i = 0;
    do {
        hit = tank->segment_hits[i];
        if (hit) {
            contact = hit->data;
            tank->corner_speed[i] = contact->point.y - tank->corners[i].y;
            tank->corners[i] = contact->point;
            tank->segment_hits[i] = 0;
            if (hit->id >= TASK_PRIORITY_PROP_FIRST &&
                hit->id <= TASK_PRIORITY_PROP_LAST) {
                offer_enemy_sound(&contact->point, ENEMY_SOUND_18_CONTACT);
            }
        } else {
            float terminal;
            if (tank->corner_speed[i] > 0) {
                tank->corner_speed[i] = 0;
            }
            tank->corners[i].y += tank->corner_speed[i];
            tank->corner_speed[i] -= tank->group->movement->gravity;
            if (tank->corner_speed[i] <
                (terminal = -tank->group->movement->terminal_speed)) {
                tank->corner_speed[i] = terminal;
            }
        }
    } while (++i < 4);

    /* corners 0 and 2 lie on one side, and 1 and 3 on the other. the gentler
     * side takes the steeper one's slope by raising one corner */
    left = tank->corners[0].y - (rear_height = tank->corners[2].y);
    right = tank->corners[1].y - tank->corners[3].y;
    if (fabs(left) > fabs(right)) {
        if (left >= 0) {
            tank->corners[1].y = tank->corners[3].y + left;
        } else {
            tank->corners[3].y = tank->corners[1].y - left;
        }
    } else if (left != right) {
        if (right >= 0) {
            tank->corners[0].y = tank->corners[2].y + right;
        } else {
            tank->corners[2].y = tank->corners[0].y - right;
        }
    }

    tank->center.x = (tank->corners[1].x + tank->corners[0].x) * FRONT_WEIGHT +
                     (tank->corners[2].x + tank->corners[3].x) * REAR_WEIGHT;
    tank->center.y = (tank->corners[0].y + tank->corners[1].y) * FRONT_WEIGHT +
                     (tank->corners[2].y + tank->corners[3].y) * REAR_WEIGHT;
    tank->center.z =
        (CORNER_Z(tank, 0, front_z) + tank->corners[1].z) * FRONT_WEIGHT +
        (CORNER_Z(tank, 2, rear_z) + tank->corners[3].z) * REAR_WEIGHT;

    *(target = &direction) = *(first_corner = &tank->corners[0]);
    njAddVector((target = &direction), (second_corner = &tank->corners[1]));
    direction.x *= 0.5F;
    direction.y *= 0.5F;
    direction.z *= 0.5F;
    njSubVector(&direction, &tank->center);
    aim_toward_vector(&tank->point.rotation, &direction, ANGLE_HALF_TURN);

    direction.x = tank->corners[0].x * SIDE_FRONT_WEIGHT +
                  tank->corners[2].x * SIDE_REAR_WEIGHT;
    direction.y = tank->corners[0].y * SIDE_FRONT_WEIGHT +
                  tank->corners[2].y * SIDE_REAR_WEIGHT;
    direction.z = tank->corners[0].z * SIDE_FRONT_WEIGHT +
                  tank->corners[2].z * SIDE_REAR_WEIGHT;
    njSubVector(&direction, &tank->center);
    njPushMatrixEx();
    rotate_x(tank->point.rotation.x);
    rotate_y(-tank->point.rotation.y);
    transform_vector(&direction, &local);
    njPopMatrixEx();
    aim_toward_vector(&angles, &local, ANGLE_HALF_TURN);
    {
        int tilt;
        Vec3 *position;
        tank->point.rotation.z = (tilt = angles.x);
        *(position = &tank->point.position) = tank->center;
    }
}
