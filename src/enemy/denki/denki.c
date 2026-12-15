#include "timing.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/denki/denki.h"
#include "archives/relocate.h"

void setup_denki(Task *task, EnemySpawn *spawn)
{
    int id = allocate_effect_id();
    Denki *enemy =
        (Denki *)create_task(task, update_denki, draw_denki, init_denki,
                             destroy_denki, sizeof(Denki), id, 0);
    enemy->owner = (EnemyTask *)task;
    ((EnemyTask *)task)->count = 1;
}

void rebase_denki(unsigned old_base, unsigned base)
{
    unsigned i;
    relocate_model_ref(&denki_models[0], old_base, base);
    relocate_model_ref(&denki_lod_model, old_base, base);
    for (i = 0; denki_motions[i]; ++i) {
        relocate_motion_ref(denki_models[0], &denki_motions[i], old_base, base);
    }

    relocate_model_ref(&denki_extra_model, old_base, base);
    relocate_motion_ref(denki_extra_model, &denki_extra_motions[0], old_base,
                        base);
    relocate_motion_ref(denki_extra_model, &denki_extra_motion_1, old_base,
                        base);
    for (i = 0; i < DENKI_PARTS; ++i) {
        relocate_model_ref(&denki_part_models[i], old_base, base);
    }
    relocate_model_ref(&denki_detail_model, old_base, base);
    relocate_motion_ref(denki_detail_model, &denki_detail_motion, old_base,
                        base);
}

int select_denki_sound(int cue, int variant)
{
    return -1;
}

#define DENKI(task) ((Denki *)(task))

void init_denki(Task *task)
{
    DENKI(task)->textures = denki_texture;
    DENKI(task)->model = denki_models[0];
    DENKI(task)->lod_model = denki_lod_model;
    DENKI(task)->motion = denki_motions[DENKI_ANIM_START];
    DENKI(task)->previous_animation = DENKI_ANIM_START;
    DENKI(task)->animation = DENKI_ANIM_START;
    DENKI(task)->started = 0;
    DENKI(task)->frame = 0;
    DENKI(task)->state = DENKI_START;
    DENKI(task)->shadow = enemy_shared_shadow;
    DENKI(task)->capsule = create_body(4, 1, 0, &denki_capsule_model);
    DENKI(task)->sphere = create_body(4, 1, 0, &denki_sphere_model);
    DENKI(task)->parts.textures = DENKI(task)->names;
    DENKI(task)->parts.count = DENKI_PART_TEXTURES;
    njMemCopy(DENKI(task)->names, denki_part_texture->textures,
              sizeof(DENKI(task)->names));
    DENKI(task)->part_delay = DENKI_PART_DELAY_MAX;
    DENKI(task)->part_timers[0] = -(2 * GAME_TICKS_PER_SECOND / 3);
    DENKI(task)->part_timers[1] = -(4 * GAME_TICKS_PER_SECOND / 3);
    DENKI(task)->part_timers[2] = -2 * GAME_TICKS_PER_SECOND;
    DENKI(task)->detail_frame = 0;
    DENKI(task)->detail_scale = DENKI_DETAIL_SCALE_MIN;
}

void destroy_denki(Task *task)
{
    Denki *enemy = (Denki *)task;
    free_body(enemy->capsule);
    free_body(enemy->sphere);
    free_effect_id(task->id);
}

#pragma opt_common_subs off
void update_denki(Task *task)
{
    Denki *enemy = (Denki *)task;
    if (enemy->owner->flags & ENEMY_DEPARTED) {
        return;
    }

    if (enemy->sound) {
        if (enemy->sound->finished) {
            delete_task(&enemy->sound->task);
            enemy->sound = 0;
        } else {
            position_effect(enemy->sound, &enemy->owner->position);
        }
    }

    denki_states[enemy->state](enemy);
    animate_denki(enemy);
    denki_joints[0].dst = &enemy->joint1;
    denki_joints[1].dst = &enemy->detail_points[0];
    denki_joints[2].dst = &enemy->detail_points[1];
    motion_points(enemy->model, enemy->motion, enemy->frame, &denki_joints);
    enemy->owner->distance =
        njDistanceP2P(&enemy->owner->position, &enemy->owner->player->position);

    njPushMatrixEx();
    njTranslateEx(&enemy->owner->position);
    rotate_y(enemy->owner->rotation.y);
    rotate_x(-enemy->owner->rotation.x);
    rotate_z(-enemy->owner->rotation.z);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_denki_collision(enemy);
    njPopMatrixEx();
}
