#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/beam/beam.h"
#include "archives/relocate.h"
#include "motion/allocate.h"
#include "sound/effect_ids.h"

void setup_beam_task(Task *task, EnemySpawn *spawn)
{
    BeamTask *enemy = (BeamTask *)create_task(
        task, update_beam_task, draw_beam_task, init_beam_task,
        destroy_beam_task, sizeof(BeamTask), allocate_effect_id(), 0);
    enemy->owner = (EnemyTask *)task;
    enemy->variant = ((EnemyTask *)task)->count - 1;
    ((EnemyTask *)task)->count = 1;
}

void rebase_beam(unsigned old_base, unsigned base)
{
    int i;

    relocate_model_ref(&sniper_model_a, old_base, base);
    relocate_model_ref(&sniper_model_b, old_base, base);

    for (i = 0; sniper_motions[i]; ++i) {
        relocate_motion_ref(sniper_model_a, &sniper_motions[i], old_base, base);
    }
}

int select_beam_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return SNIPER_SFX_WAKE;
    case ENEMY_CUE_MOVE:
        return ENEMY_SFX_MOVE_SOLO;
    case ENEMY_CUE_ONISHIMA:
        return SNIPER_SFX_ONISHIMA;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_AIM:
    case ENEMY_CUE_DISPATCH:
    case ENEMY_CUE_ATTACK:
    default:
        return -1;
    }
}

void init_beam_task(Task *task)
{
    BEAM(task)->textures = sniper_texture;
    BEAM(task)->model = sniper_model_a;
    BEAM(task)->far_model = sniper_model_b;
    /* 0 is SNIPER_ANIM_TURN */
    BEAM(task)->previous_animation = 0;
    BEAM(task)->animation = SNIPER_ANIM_TURN;
    BEAM(task)->started = 0;
    BEAM(task)->frame = 0.0F;
    BEAM(task)->overlay_frame = 0.0F;
    BEAM(task)->blend_frame = 0.0F;
    BEAM(task)->state = SNIPER_SETUP;
    BEAM(task)->shadow = enemy_shared_shadow;
    BEAM(task)->part_model = enemy_shared_model_c;
    BEAM(task)->part_motion = 0;
    BEAM(task)->pose =
        allocate_motion(BEAM(task)->model, sniper_motions[SNIPER_CLIP_IDLE], 1);
    BEAM(task)->segment = create_segment(task->id);
    BEAM(task)->beam = create_body(16, 1, 0, &enemy_beam_model);
}

void destroy_beam_task(Task *task)
{
    syFree(BEAM(task)->pose);
    free_segment(BEAM(task)->segment);
    free_body(BEAM(task)->beam);
    if (BEAM(task)->body) {
        free_body(BEAM(task)->body);
    }
    if (BEAM(task)->group) {
        free_collision_group(BEAM(task)->group);
    }
    free_effect_id(task->id);
}
