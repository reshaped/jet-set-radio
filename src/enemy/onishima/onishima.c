#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/onishima/onishima.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "archives/relocate.h"

void setup_onishima(Task *task, EnemySpawn *spawn)
{
    int id = allocate_effect_id();
    Onishima *enemy = (Onishima *)create_task(
        task, update_onishima, draw_onishima, init_onishima, destroy_onishima,
        sizeof(Onishima), id, 0);

    enemy->owner = (EnemyTask *)task;
    enemy->waypoint_count = spawn->count;
    enemy->points = spawn->data;
    enemy->waypoint_index = 0;
}

void rebase_onishima(unsigned old_base, unsigned base)
{
    unsigned i;

    relocate_model_ref(&onishima_model_a, old_base, base);
    relocate_model_ref(&onishima_model_b, old_base, base);
    relocate_model_ref(&onishima_model_c, old_base, base);
    relocate_model_ref(&onishima_model_d, old_base, base);
    for (i = 0; onishima_motions[i]; ++i) {
        relocate_motion_ref(onishima_model_a, &onishima_motions[i], old_base,
                            base);
    }
}

int select_onishima_sound(int cue, int variant)
{
    (void)variant;
    switch (cue) {
    case ENEMY_CUE_ONISHIMA:
        return ENEMY_SFX_ONISHIMA;
    }
    return -1;
}

void init_onishima(Task *task)
{
    Onishima *enemy = ONISHIMA(task);

    enemy->state = ONISHIMA_START;
    enemy->model = onishima_model_a;
    enemy->textures = onishima_texture;
    enemy->previous_animation = ONISHIMA_ANIM_REST;
    enemy->animation = ONISHIMA_ANIM_REST;
    enemy->shadow = enemy_shared_shadow;
    enemy->effect_model = enemy_shared_model_a;
    enemy->effect_texture = enemy_shared_texture;
    enemy->effect_motion = 0;
    enemy->movement = &onishima_movement;
    enemy->brake =
        enemy->movement->deceleration - enemy->movement->acceleration;
    enemy->motion =
        allocate_motion(enemy->model, onishima_motions[ONISHIMA_CLIP_POSE], 1);
    enemy->secondary =
        allocate_motion(enemy->model, onishima_motions[ONISHIMA_CLIP_POSE], 1);
    enemy->segment = create_segment(task->id);
    enemy->capsule = create_body(4, 5, 0, &onishima_capsule_model);
    enemy->sphere = create_body(4, 5, 0, &onishima_sphere_model);
    enemy->sounds[ONISHIMA_SOUND_FIRE] = 0;
    enemy->sounds[ONISHIMA_SOUND_MOVE] = 0;
    enemy->sounds[ONISHIMA_SOUND_ACTION] = 0;
}

void destroy_onishima(Task *task)
{
    Onishima *enemy = ONISHIMA(task);

    syFree(enemy->motion);
    syFree(enemy->secondary);
    free_segment(enemy->segment);
    free_body(enemy->capsule);
    free_body(enemy->sphere);
    free_effect_id(task->id);
}
