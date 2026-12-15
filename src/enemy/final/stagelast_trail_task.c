#include "enemy/final/stagelast_trail.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"

/* the play_enemy_sound code a trail plays again each time it ends */
#define TRAIL_SOUND 0x180000

void init_trail(Trail *trail);
void destroy_trail(Trail *trail);
void update_trail(Trail *trail);

Task *create_trail(Task *parent, TrailSource *source)
{
    int id = allocate_effect_id();
    Trail *trail =
        (Trail *)create_task(parent, (TaskCallback)update_trail,
                             (TaskCallback)draw_trail, (TaskCallback)init_trail,
                             (TaskCallback)destroy_trail, sizeof(Trail), id, 0);
    trail->source = source;
    return &trail->task;
}

#pragma opt_propagation off
void init_trail(Trail *trail)
{
    int i;
    trail->state = TRAIL_BEGIN;
    trail->flags = 0;
    trail->tip_texture = 0;
    trail->texture = 0;
    trail->segment = create_segment(trail->task.id);
    trail->segment->tag = 64;
    /* the original tests i once, then steps a byte offset through
     * trail->bodies */
    i = 0;
    if (i < TRAIL_COUNT) {
        int offset = 0;
        do {
            *(CollisionBody **)((char *)trail->bodies + offset) =
                create_body(32, 1, 0, &stagelast_trail_model);
            ++i;
            offset += sizeof(*trail->bodies);
        } while (i < TRAIL_COUNT);
    }
}

void destroy_trail(Trail *trail)
{
    int i;
    free_segment(trail->segment);
    for (i = 0; i < TRAIL_COUNT; ++i) {
        free_body(trail->bodies[i]);
    }
    free_effect_id(trail->task.id);
}

#pragma opt_propagation on
#pragma opt_common_subs off
void update_trail(Trail *trail)
{
    if (trail->flags & TRAIL_FINISHED) {
        return;
    }
    stagelast_trail_steps[trail->state](trail);
    if (trail->sound) {
        if (trail->sound->finished) {
            delete_task(&trail->sound->task);
            trail->sound = 0;
        } else {
            position_effect(trail->sound, trail->points);
        }
    } else {
        trail->sound =
            play_enemy_sound(&trail->task, trail->points, TRAIL_SOUND);
    }
    njPushMatrixEx();
    trail->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(trail->task.matrix));
    njPopMatrixEx();
}
