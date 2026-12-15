#include "motion/vector.h"
#include "motion/angles.h"
#include "enemy/rivals/scene_trio.h"
#include "enemy/enemy_sound_slots.h"

void throw_scene_models(Task *task)
{
    Vec3 from = TRIO(task)->enemy->position;
    TrioSpawn *target = TRIO(task)->throw_targets;
    unsigned i;
    TRIO(task)->enemy->flags |= TRIO_THROWN;
    from.y += 10;
    for (i = 0; i < TRIO(task)->throw_count; ++i, ++target) {
        throw_scene_model(&from, &target->position, target->variant);
    }
}

void turn_scene_enemy(Task *task)
{
    TRIO(task)->yaw = TRIO(task)->enemy->rotation.y + ANGLE_QUARTER_TURN;
    TRIO(task)->overlay = enemy_shared_motion_e;
    TRIO(task)->enemy->flags |= TRIO_TURNING;
}

void aim_scene_enemy_spray(Task *task)
{
    Vec3 delta = scene_enemy_action_targets[1].dst[1];
    TRIO(task)->spray_position = scene_enemy_action_targets[1].dst[1];
    njSubVector(&delta, scene_enemy_action_targets[1].dst);
    if (TRIO(task)->target) {
        if (vector_dot(&delta, &TRIO(task)->target->normal) < -0.4F) {
            aim_toward_vector(&TRIO(task)->spray_rotation, &delta,
                              ANGLE_HALF_TURN);
            TRIO(task)->enemy->flags |= TRIO_SPRAYING;
            offer_enemy_sound(&TRIO(task)->enemy->position, ENEMY_SOUND_TRIO);
        }
    } else if (vector_dot(&delta, &TRIO(task)->direction) > 0.4F) {
        aim_toward_vector(&TRIO(task)->spray_rotation, &delta, ANGLE_HALF_TURN);
        TRIO(task)->enemy->flags |= TRIO_SPRAYING;
        offer_enemy_sound(&TRIO(task)->enemy->position, ENEMY_SOUND_TRIO);
    }
}
