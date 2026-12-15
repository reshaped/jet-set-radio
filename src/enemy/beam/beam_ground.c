#include "runtime.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/beam/beam.h"
#include "player/player.h"
#include "collision/contact.h"

void check_beam_ground(Task *task)
{
    Hit *hit;
    SegmentHit *contact;
    Vec3 delta;
    if (BEAM(task)->owner->flags & ENEMY_HIDDEN) {
        return;
    }
    BEAM(task)->previous = BEAM(task)->owner->position;
    BEAM(task)->owner->flags &= ~ENEMY_OBSTACLE;
    if (BEAM(task)->owner->speed == 0.0F &&
        BEAM(task)->vertical_speed == 0.0F) {
        BEAM(task)->owner->position = BEAM(task)->next_position;
        return;
    }
    hit = BEAM(task)->hits;
    if (hit) {
        contact = hit->data;
        BEAM(task)->next_position.x = contact->point.x;
        BEAM(task)->next_position.z = contact->point.z;
        if (enemy_ignores_hit_tag(hit->tag)) {
            njMemCopy(&BEAM(task)->normal, &contact->plane.normal,
                      sizeof(Vec3));
            BEAM(task)->next_position.x += BEAM(task)->normal.x;
            BEAM(task)->next_position.y += BEAM(task)->normal.y;
            BEAM(task)->next_position.z += BEAM(task)->normal.z;
        }
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            BEAM(task)->owner->flags |= ENEMY_OBSTACLE;
        }
    }
    if (hit) {
        contact = hit->data;
        BEAM(task)->next_position.y = contact->point.y;
        delta.x = BEAM(task)->next_position.x - BEAM(task)->owner->position.x;
        delta.y = 0.0F;
        delta.z = BEAM(task)->next_position.z - BEAM(task)->owner->position.z;
        BEAM(task)->vertical_speed =
            BEAM(task)->next_position.y - BEAM(task)->owner->position.y;
        aim_toward_vector(&BEAM(task)->owner->rotation, &delta,
                          enemy_beam_settings.turn_step);
        BEAM(task)->owner->position = BEAM(task)->next_position;
        BEAM(task)->owner->flags &= ~ENEMY_AIRBORNE;
    } else {
        BEAM(task)->owner->position = BEAM(task)->next_position;
        if (BEAM(task)->vertical_speed > 0.0F) {
            BEAM(task)->vertical_speed = 0.0F;
        } else {
            BEAM(task)->vertical_speed -= enemy_beam_settings.gravity;
            if (BEAM(task)->vertical_speed < -enemy_beam_settings.fall_speed) {
                BEAM(task)->vertical_speed = -enemy_beam_settings.fall_speed;
            }
        }
        BEAM(task)->owner->rotation.x = 0;
        BEAM(task)->owner->flags |= ENEMY_AIRBORNE;
    }
    if (!(BEAM(task)->owner->flags & ENEMY_OBSTACLE)) {
        BEAM(task)->turn_side = 0;
    }
}

void move_beam_task(Task *task)
{
    Vec3 direction;
    /* only the last three lines read next_position and the owner's speed
     * through next and speed */
    Vec3 *next = &BEAM(task)->next_position;
    float *speed = &BEAM(task)->owner->speed;
    if (BEAM(task)->owner->speed < enemy_beam_settings.max_speed) {
        BEAM(task)->owner->speed += enemy_beam_settings.acceleration;
        if (BEAM(task)->owner->speed > enemy_beam_settings.max_speed) {
            BEAM(task)->owner->speed = enemy_beam_settings.max_speed;
        }
    }
    if (BEAM(task)->owner->flags & ENEMY_OBSTACLE) {
        BEAM(task)->turn_side = rand() / RAND_RANGE + 0.5F;
        turn_perpendicular(&BEAM(task)->normal, &BEAM(task)->owner->rotation,
                           BEAM(task)->turn_side);
    }
    angles_to_vector(&BEAM(task)->owner->rotation, &direction);
    next->x += direction.x * *speed;
    next->y += BEAM(task)->vertical_speed;
    next->z += direction.z * *speed;
}

int beam_player_ahead_in_range(Task *task)
{
    float range;
    Vec3 delta = BEAM(task)->owner->player->position;
    njSubVector(&delta, &BEAM(task)->owner->position);
    range = enemy_beam_settings.range;
    if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z <
            range * range &&
        vector_dot(&BEAM(task)->direction, &delta) > 0.0F) {
        return 1;
    }
    return 0;
}
