#include "draw/ninja_state.h"
#include "timing.h"
#include "task/factories.h"
#include "enemy/final/stagelast_set00.h"
#include "effect/effect_motion.h"
#include "motion/allocate.h"
#include "task/pool.h"

float (*stagelast_set00_matrix)[4];

void update_set00(Set00Task *);
void draw_set00(Set00Task *);
void init_set00(Set00Task *);
void destroy_set00(Set00Task *);
void animate_set00(Set00Task *);

Task *create_set00(Task *parent)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task(parent, (TaskCallback)update_set00,
                       (TaskCallback)draw_set00, (TaskCallback)init_set00,
                       (TaskCallback)destroy_set00, sizeof(Set00Task), id,
                       TASK_WHEN_BUSY);
}

void set_stagelast_matrix(float matrix[4][4])
{
    stagelast_set00_matrix = matrix;
}

void init_set00(Set00Task *actor)
{
    actor->reserved_before_state = 0;
    actor->state = actor->previous = SET00_LOOP;
    actor->texture_timer = 0;
    actor->sound_timer = 7 * GAME_TICKS_PER_SECOND;
    actor->current =
        allocate_motion(stagelast_set17_model, stagelast_set17_motions[0], 1);
    actor->from =
        allocate_motion(stagelast_set17_model, stagelast_set17_motions[0], 1);
    actor->motion = stagelast_set17_motions[SET00_LOOP];
    actor->frame = 0;
    actor->base_frame = actor->left_frame = actor->right_frame = 0;
    actor->weight = 1;
    actor->base = create_collision_group(stagelast_set00_collision);
    actor->alternate = create_collision_group(stagelast_set01_collision);
    actor->target = create_standard_target(stagelast_set17_targets[0]);
    actor->effect = player_effect_models[17];
    actor->effect_motion = player_effect_motions[17];
    actor->effect_frame = 0;
}

void destroy_set00(Set00Task *actor)
{
    syFree(actor->current);
    syFree(actor->from);
    free_collision_group(actor->base);
    free_collision_group(actor->alternate);
    free_if_nonnull(actor->target);
}

void update_set00(Set00Task *actor)
{
    if (stagelast_phase < FINAL_PREPARE_CLEAR) {
        update_set00_base(actor);
    } else {
        update_set00_alternate(actor);
    }
    animate_set00(actor);
}

void draw_set00(Set00Task *actor)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    if (stagelast_phase < FINAL_PREPARE_CLEAR) {
        draw_set00_base(actor);
    } else {
        draw_set00_alternate(actor);
    }
}
