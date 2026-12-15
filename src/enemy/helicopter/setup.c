#include "enemy/enemy_banks.h"
#include "enemy/enemy_resources.h"
#include "enemy/helicopter/helicopter.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "task/pool.h"
#include "archives/relocate.h"

void setup_helicopter(Task *task, EnemySpawn *spawn)
{
    Helicopter *v;

    if (spawn->type == ENEMY_HELICOPTER) {
        v = (Helicopter *)create_task(
            task, update_helicopter, draw_helicopter, init_helicopter,
            destroy_helicopter, sizeof(Helicopter), allocate_effect_id(), 0);
    } else {
        v = (Helicopter *)create_task(
            task, update_helicopter, draw_helicopter, init_alternate_helicopter,
            destroy_helicopter, sizeof(Helicopter), allocate_effect_id(), 0);
        if (spawn->type == ENEMY_HEAVY_HELICOPTER_ALT) {
            v->variant = HELICOPTER_HIGH_ALTITUDE;
        }
    }
    v->enemy = (EnemyTask *)task;
    v->point_count = spawn->count;
    v->points = spawn->data;
}

#define REBASE(name, bank)                                                     \
    void name(unsigned old_base, unsigned base)                                \
    {                                                                          \
        int i;                                                                 \
                                                                               \
        relocate_model_ref(&bank##_models[0], old_base, base);                 \
        relocate_model_ref(&bank##_secondary, old_base, base);                 \
        relocate_model_ref(&bank##_shadow, old_base, base);                    \
        for (i = 0; bank##_motions[i]; ++i)                                    \
            relocate_motion_ref(bank##_models[0], &bank##_motions[i],          \
                                old_base, base);                               \
                                                                               \
        relocate_model_ref(&bank##_alternate, old_base, base);                 \
        relocate_model_ref(&bank##_alternate_low, old_base, base);             \
        for (i = 0; bank##_extra_motions[i]; ++i)                              \
            relocate_motion_ref(bank##_alternate, &bank##_extra_motions[i],    \
                                old_base, base);                               \
                                                                               \
        relocate_collision_ref(&bank##_nodes[0], old_base, base);              \
        relocate_collision_ref(&bank##_group_node, old_base, base);            \
        relocate_model_ref(&bank##_detail_model, old_base, base);              \
        relocate_motion_ref(bank##_detail_model, &bank##_detail_motion,        \
                            old_base, base);                                   \
        relocate_model_ref(&bank##_extra_models[0], old_base, base);           \
        relocate_motion_ref(bank##_extra_models[0],                            \
                            &bank##_extra_pair_motions[0], old_base, base);    \
        relocate_model_ref(&bank##_extra_model_1, old_base, base);             \
        relocate_motion_ref(bank##_extra_model_1, &bank##_extra_pair_motion_1, \
                            old_base, base);                                   \
        for (i = 0; bank##_part_models[i]; ++i) {                              \
            relocate_model_ref(&bank##_part_models[i], old_base, base);        \
            relocate_motion_ref(bank##_part_models[i],                         \
                                &bank##_part_motions[i], old_base, base);      \
        }                                                                      \
    }

REBASE(rebase_helicopter, helicopter)
REBASE(rebase_alternate_helicopter, alternate_helicopter)

#define ACTOR(t) ((Helicopter *)(t))

#define INITIALIZE(bank, kind)                                                 \
    void init_##bank(Task *task)                                               \
    {                                                                          \
        ACTOR(task)->movement = &bank##_movement;                              \
        ACTOR(task)->timing = &bank##_timing;                                  \
        ACTOR(task)->variant = kind;                                           \
        ACTOR(task)->bounds = &helicopter_bounds;                              \
        ACTOR(task)->model = bank##_models[0];                                 \
        ACTOR(task)->secondary = bank##_secondary;                             \
        ACTOR(task)->textures = bank##_model_textures[0];                      \
        ACTOR(task)->alternate = bank##_alternate;                             \
        ACTOR(task)->alternate_low = bank##_alternate_low;                     \
        ACTOR(task)->alternate_textures = bank##_alternate_textures;           \
        ACTOR(task)->shadow = bank##_shadow;                                   \
        ACTOR(task)->motions = bank##_motions;                                 \
        ACTOR(task)->extra_motions = bank##_extra_motions;                     \
        ACTOR(task)->part_models = bank##_part_models;                         \
        ACTOR(task)->part_motions = bank##_part_motions;                       \
        ACTOR(task)->part_textures = bank##_part_texture;                      \
        ACTOR(task)->model_body = create_body(4, 1, 0, bank##_nodes[0]);       \
        ACTOR(task)->group = create_collision_group(bank##_group_node);        \
        init_helicopter_common(ACTOR(task));                                   \
    }

INITIALIZE(helicopter, HELICOPTER_STANDARD)
INITIALIZE(alternate_helicopter, HELICOPTER_HEAVY)

void destroy_helicopter(Task *task)
{
    syFree(ACTOR(task)->baked);
    free_segment(ACTOR(task)->segment);
    free_body(ACTOR(task)->body);
    free_body(ACTOR(task)->model_body);
    free_collision_group(ACTOR(task)->group);
    free_effect_id(ACTOR(task)->task.id);
}
