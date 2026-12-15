#include "enemy/fire_squad/fire_squad.h"
#include "enemy/fire_squad/trail.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound_slots.h"

FireSquadTrail *
create_fire_squad_member_trail(Task *task, FireSquadSource *source, int fast)
{
    int id = allocate_effect_id();
    FireSquadTrail *trail = (FireSquadTrail *)create_task(
        task, (TaskCallback)update_fire_squad_member_trail,
        (TaskCallback)draw_fire_squad_member_trail,
        (TaskCallback)init_fire_squad_member_trail,
        (TaskCallback)destroy_fire_squad_member_trail, sizeof(FireSquadTrail),
        id, 0);
    trail->source = source;
    if (fast == 1) {
        trail->rates = fire_squad_fast_rates;
    } else {
        trail->rates = fire_squad_rates;
    }
    return trail;
}

#pragma opt_propagation off
void init_fire_squad_member_trail(FireSquadTrail *trail)
{
    int i;
    trail->state = FIRE_TRAIL_START;
    trail->flags = 0;
    trail->tip_texture = 0;
    trail->texture = 0;
    trail->segment = create_segment(trail->task.id);
    trail->segment->tag = 64;
    /* the original tests i once, then steps a byte offset through
     * trail->bodies */
    i = 0;
    if (i < FIRE_SQUAD_SAMPLES) {
        int offset = 0;
        do {
            *(CollisionBody **)((char *)trail->bodies + offset) =
                create_body(32, 9, 0, &fire_squad_sphere_model);
            ++i;
            offset += sizeof(*trail->bodies);
        } while (i < FIRE_SQUAD_SAMPLES);
    }
}

void destroy_fire_squad_member_trail(FireSquadTrail *trail)
{
    int i;
    free_segment(trail->segment);
    for (i = 0; i < FIRE_SQUAD_SAMPLES; ++i) {
        free_body(trail->bodies[i]);
    }
    free_effect_id(trail->task.id);
}

#pragma opt_propagation on
void update_fire_squad_member_trail(FireSquadTrail *trail)
{
    if (trail->flags & TRAIL_FINISHED) {
        return;
    }
    fire_squad_states[trail->state](&trail->task);
    offer_enemy_sound(trail->points, ENEMY_SOUND_16_TRAIL);
    njPushMatrixEx();
    trail->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(trail->task.matrix));
    njPopMatrixEx();
}
