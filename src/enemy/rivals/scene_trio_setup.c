#include "enemy/enemy_banks.h"
#include "ninja_memory.h"
#include "enemy/rivals/scene_trio.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "archives/relocate.h"
#include "effect/player_effect_assets.h"

void setup_scene_trio(Task *task, EnemySpawn *spawn)
{
    TrioSpawn *data = spawn->data;
    Trio *trio = (Trio *)create_task_with_arg(
        task, update_scene_trio, draw_scene_trio, init_scene_trio,
        destroy_scene_trio, sizeof(Trio), allocate_effect_id(), spawn, 0);
    trio->enemy = (EnemyTask *)task;
    trio->throw_count = spawn->count - 1;
    ((EnemyTask *)task)->count = 1;
    njMemCopy(&((EnemyTask *)task)->rotation, &data->rotation, sizeof(Angles));
}

#define REBASE_TRIO(id)                                                        \
    relocate_model_ref(&id##_first_model, old_base, base);                     \
    relocate_model_ref(&id##_main_model, old_base, base);                      \
    relocate_model_ref(&id##_second_model, old_base, base);                    \
    relocate_model_ref(&id##_third_model, old_base, base);                     \
    relocate_motion_ref(id##_first_model, &id##_motions[0], old_base, base);   \
    relocate_motion_ref(id##_first_model, &id##_motions[1], old_base, base);   \
    relocate_motion_ref(id##_first_model, &id##_motions[2], old_base, base)

void rebase_love_shockers(unsigned old_base, unsigned base)
{
    REBASE_TRIO(love_shockers);
}

void rebase_poison_jam(unsigned old_base, unsigned base)
{
    REBASE_TRIO(poison_jam);
}

void rebase_noise_tanks(unsigned old_base, unsigned base)
{
    REBASE_TRIO(noise_tanks);
}

#define LOAD_TRIO(id, sound_id)                                                \
    TRIO(task)->textures = id##_model_textures[data->variant];                 \
    TRIO(task)->low_textures = id##_extra_texture;                             \
    TRIO(task)->model = id##_first_model;                                      \
    TRIO(task)->turned_model = id##_main_model;                                \
    TRIO(task)->low_model = id##_second_model;                                 \
    TRIO(task)->turned_low_model = id##_third_model;                           \
    TRIO(task)->motions = id##_motions;                                        \
    scene_enemy_action_targets[1].src = id##_spray_offsets;                    \
    TRIO(task)->sound_code = (sound_id)

void init_scene_trio(Task *task, void *arg)
{
    EnemySpawn *spawn = arg;
    unsigned type = spawn->type;
    TrioSpawn *data = spawn->data;
    TRIO(task)->throw_targets = data + 1;
    if (type == ENEMY_LOVE_SHOCKERS) {
        LOAD_TRIO(love_shockers, 0x120005);
    } else if (type == ENEMY_POISON_JAM) {
        LOAD_TRIO(poison_jam, 0x130005);
    } else {
        LOAD_TRIO(noise_tanks, 0x140005);
    }

    TRIO(task)->previous_animation = TRIO_ANIM_IDLE;
    TRIO(task)->animation = TRIO_ANIM_IDLE;
    TRIO(task)->started = 0;
    TRIO(task)->frame = 0;
    TRIO(task)->blend_frame = 0;
    TRIO(task)->state = TRIO_START;
    TRIO(task)->shadow = enemy_shared_shadow;
    player_effect_assets(EFFECT_SPRAY, &TRIO(task)->spray_model,
                         &TRIO(task)->spray_textures,
                         &TRIO(task)->spray_motion);
    TRIO(task)->spray_frame = 0;
    TRIO(task)->overlay = 0;
    TRIO(task)->overlay_frame = 0;
    TRIO(task)->pose = allocate_motion(TRIO(task)->model,
                                       TRIO(task)->motions[TRIO_ANIM_IDLE], 1);
    TRIO(task)->segment = create_segment(task->id);
    TRIO(task)->body = create_body(4, 1, 0, scene_enemy_action_bodies);
    TRIO(task)->sound = 0;
}

void destroy_scene_trio(Task *task)
{
    syFree(TRIO(task)->pose);
    free_segment(TRIO(task)->segment);
    free_body(TRIO(task)->body);
    free_effect_id(task->id);
}
