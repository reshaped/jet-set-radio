#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/turban/turban.h"
#include "motion/allocate.h"
#include "archives/relocate.h"

void setup_turban(Task *task, EnemySpawn *spawn)
{
    int id = allocate_effect_id();
    Turban *enemy = (Turban *)create_task(
        task, update_turban, draw_turban, (TaskCallback)init_turban,
        destroy_turban, sizeof(Turban), id, 0);
    enemy->owner = (EnemyTask *)task;
}

void rebase_turban(unsigned old_base, unsigned base)
{
    unsigned i;
    relocate_model_ref(&turban_models[0], old_base, base);
    relocate_model_ref(&turban_lod_model, old_base, base);
    for (i = 0; turban_motions[i]; ++i) {
        relocate_motion_ref(turban_models[0], &turban_motions[i], old_base,
                            base);
    }
    relocate_model_ref(&turban_extra_model, old_base, base);
}

int select_turban_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_ONISHIMA:
        return ENEMY_SFX_ONISHIMA;
    }
    return -1;
}

void init_turban(Turban *enemy)
{
    unsigned i;
    enemy->state = TURBAN_START;
    enemy->model = turban_models[0];
    enemy->textures = turban_texture;
    enemy->previous_animation = TURBAN_ANIM_REST;
    enemy->animation = TURBAN_ANIM_REST;
    enemy->shadow = enemy_shared_shadow;
    enemy->unused_model = turban_extra_model;
    enemy->effect_motion = 0;
    enemy->settings = &turban_settings;
    enemy->unused_speed =
        enemy->settings->deceleration - enemy->settings->acceleration;
    enemy->pose =
        allocate_motion(enemy->model, turban_motions[TURBAN_CLIP_WAKE], 1);
    enemy->previous_pose =
        allocate_motion(enemy->model, turban_motions[TURBAN_CLIP_WAKE], 1);
    enemy->segment = create_segment(enemy->task.id);
    enemy->capsule = create_body(4, 5, 0, &turban_body_23);
    for (i = 0; i < TURBAN_TRAIL_SPHERES; ++i) {
        enemy->spheres[i] = create_body(4, 1, 0, &turban_body_27);
    }
    enemy->sounds[TURBAN_SOUND_CONTACT] = 0;
    enemy->sounds[TURBAN_SOUND_MOVE] = 0;
    enemy->sounds[TURBAN_SOUND_ACTION] = 0;
}

void destroy_turban(Task *task)
{
    Turban *enemy = (Turban *)task;
    unsigned i;
    syFree(enemy->pose);
    syFree(enemy->previous_pose);
    free_segment(enemy->segment);
    free_body(enemy->capsule);
    for (i = 0; i < TURBAN_TRAIL_SPHERES; ++i) {
        free_body(enemy->spheres[i]);
    }
    free_effect_id(task->id);
}
