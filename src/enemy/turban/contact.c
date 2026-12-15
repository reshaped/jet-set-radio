#pragma opt_common_subs off
#pragma opt_propagation off
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/turban/turban.h"
#include "collision/contact.h"

void resolve_turban_contacts(Turban *enemy)
{
    Hit *hit;
    SegmentHit *ground;
    Vec3 delta;
    int i;
    EnemyTask *owner = enemy->owner;

    if (!(owner->flags & ENEMY_AIRBORNE) && owner->speed == 0.0F &&
        owner->vertical_speed == 0.0F) {
        goto check_spheres;
    }

    hit = enemy->ground_hits;
    if (hit) {
        ground = hit->data;
        enemy->position.x = ground->point.x;
        enemy->position.z = ground->point.z;
        enemy->owner->flags &= ~ENEMY_OBSTACLE;
        njMemCopy(&enemy->normal, &ground->plane.normal, sizeof(Vec3));
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            enemy->owner->flags |= ENEMY_OBSTACLE;
        }
        if (hit) {
            /* @bug Turban's height comes from ground even where a later hit
             * grounds him. ground is the first hit, and gives him his x and z
             * too. a later hit grounds him where enemy_ignores_hit_tag names
             * ground's tag */
            enemy->position.y = ground->point.y;
            enemy->owner->vertical_speed =
                enemy->position.y - enemy->owner->position.y;
            enemy->owner->flags &= ~ENEMY_AIRBORNE;
        } else {
            enemy->owner->flags |= ENEMY_AIRBORNE;
        }
    } else {
        owner->flags |= ENEMY_AIRBORNE;
    }

    delta.x = enemy->position.x - enemy->owner->position.x;
    delta.y = enemy->position.y - enemy->owner->position.y;
    delta.z = enemy->position.z - enemy->owner->position.z;
    aim_toward_vector(&enemy->owner->rotation, &delta,
                      enemy->settings->turn_limit);
    enemy->owner->position = enemy->position;
    if (enemy->owner->flags & ENEMY_AIRBORNE) {
        enemy->owner->vertical_speed -= enemy->settings->gravity;
        if (enemy->owner->vertical_speed > 0.0F) {
            enemy->owner->vertical_speed = 0.0F;
        }
        {
            EnemyTask *falling = enemy->owner;
            float fall = -enemy->settings->fall_speed;
            if (falling->vertical_speed < fall) {
                enemy->owner->vertical_speed = fall;
            }
        }
        enemy->owner->rotation.x = 0;
    }
    if (enemy->owner->flags & ENEMY_OBSTACLE) {
        enemy->normal.y = 0.0F;
        njUnitVector(&enemy->normal);
    }

check_spheres:
    i = 0;
    if (i < TURBAN_TRAIL_SPHERES) {
        /* off stays i * sizeof(Hit *), so the test and the body both read
         * sphere_hits[i] */
        int off = i;
        do {
            if (*(Hit **)((char *)enemy->sphere_hits + off)) {
                PairHit *pair = enemy->sphere_hits[i]->data;
                if (enemy->sounds[TURBAN_SOUND_CONTACT]) {
                    delete_task(&enemy->sounds[TURBAN_SOUND_CONTACT]->task);
                }
                enemy->sounds[TURBAN_SOUND_CONTACT] = play_enemy_sound(
                    &enemy->task, &pair->position, TURBAN_SFX_TRAIL_HIT);
                break;
            }
            ++i;
            off += sizeof(Hit *);
        } while (i < TURBAN_TRAIL_SPHERES);
    }
}
