#include "motion/aim.h"
#include "runtime.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/rivals/scene_trio.h"
#include "collision/contact.h"

#define OWNER(task) (TRIO(task)->enemy)

#pragma opt_common_subs off
void resolve_scene_enemy(Task *task)
{
    Hit *hit;
    SegmentHit *ground;
    Vec3 delta;

    if (OWNER(task)->flags & ENEMY_HIDDEN) {
        return;
    }
    OWNER(task)->flags &= ~ENEMY_OBSTACLE;
    if (OWNER(task)->speed == 0 && TRIO(task)->vertical_speed == 0) {
        OWNER(task)->position = TRIO(task)->position;
        return;
    }
    hit = TRIO(task)->hits;
    if (hit) {
        ground = hit->data;
        TRIO(task)->position.x = ground->point.x;
        TRIO(task)->position.z = ground->point.z;
        if (enemy_ignores_hit_tag(hit->tag)) {
            njMemCopy(&TRIO(task)->normal, &ground->plane.normal, sizeof(Vec3));
            TRIO(task)->position.x += TRIO(task)->normal.x;
            TRIO(task)->position.y += TRIO(task)->normal.y;
            TRIO(task)->position.z += TRIO(task)->normal.z;
        }
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            OWNER(task)->flags |= ENEMY_OBSTACLE;
            TRIO(task)->animation = TRIO_ANIM_REACT;
        }
    }
    if (hit) {
        ground = hit->data;
        TRIO(task)->position.y = ground->point.y;
        delta.x = TRIO(task)->position.x - OWNER(task)->position.x;
        delta.y = TRIO(task)->position.y - OWNER(task)->position.y;
        delta.z = TRIO(task)->position.z - OWNER(task)->position.z;
        aim_toward_vector(&OWNER(task)->rotation, &delta,
                          scene_enemy_action_settings.turn_limit);
        OWNER(task)->position = TRIO(task)->position;
        TRIO(task)->vertical_speed = delta.y;
        OWNER(task)->flags &= ~ENEMY_AIRBORNE;
    } else {
        OWNER(task)->position = TRIO(task)->position;
        if (TRIO(task)->vertical_speed > 0) {
            TRIO(task)->vertical_speed = 0;
        } else {
            float limit;
            TRIO(task)->vertical_speed -=
                scene_enemy_action_settings.movement[0].acceleration;
            limit = scene_enemy_action_settings.movement[0].max_speed;
            limit = -limit;
            if (TRIO(task)->vertical_speed < limit) {
                TRIO(task)->vertical_speed = limit;
            }
        }
        OWNER(task)->rotation.x = 0;
        OWNER(task)->flags |= ENEMY_AIRBORNE;
    }
    TRIO(task)->hits = 0;
    if (!(OWNER(task)->flags & ENEMY_OBSTACLE)) {
        TRIO(task)->turn_side = 0;
    }
}

#pragma opt_common_subs reset
void move_scene_enemy(Task *task)
{
    Vec3 *position = &TRIO(task)->position;
    float *speed = &OWNER(task)->speed;
    Vec3 direction;
    Angles angles = scene_enemy_action_origin;
    if (OWNER(task)->speed <
        scene_enemy_action_settings.movement[1].max_speed) {
        OWNER(task)->speed +=
            scene_enemy_action_settings.movement[1].acceleration;
        if (OWNER(task)->speed >
            scene_enemy_action_settings.movement[1].max_speed) {
            OWNER(task)->speed =
                scene_enemy_action_settings.movement[1].max_speed;
        }
    }
    if (OWNER(task)->flags & ENEMY_OBSTACLE) {
        TRIO(task)->turn_side = (int)(rand() / RAND_RANGE + 0.5F);
        turn_perpendicular(&TRIO(task)->normal, &OWNER(task)->rotation,
                           TRIO(task)->turn_side);
    }
    angles.y = OWNER(task)->rotation.y;
    angles_to_vector(&angles, &direction);
    position->x += direction.x * *speed;
    position->y += TRIO(task)->vertical_speed;
    position->z += direction.z * *speed;
    if (!(OWNER(task)->flags & TRIO_THROWN) &&
        njDistanceP2P(&OWNER(task)->position, &TRIO(task)->origin) >
            scene_enemy_action_settings.movement[1].distance) {
        OWNER(task)->flags |= TRIO_THROWN;
    }
}
