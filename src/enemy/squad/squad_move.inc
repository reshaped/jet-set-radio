/* move_enemy_squad.c and move_guard.c each define REGISTER_GROUND_SEGMENT and
 * include this file. the image holds its code once for squads and once for
 * guards */
#include "collision/segment_call.h"

/* the ground segment runs from PROBE_RISE above position to PROBE_DROP
 * below next_position */
#define PROBE_RISE 3.0F
#define PROBE_DROP 1.0F

static inline void register_squad_segment(SquadTask *s, Vec3 *start, Vec3 *end)
{
#ifdef __MWERKS__
    /* the original computes start and end again, from R15 after the two
     * pushes. REGISTER_GROUND_SEGMENT's end lies 8 bytes past R15 there, and
     * its start a vector further. those offsets hold only while CodeWarrior
     * inlines this function into REGISTER_GROUND_SEGMENT */
    register char *end_sp, *start_sp;
    Hit **hits;

    push_int_argument(99);
    push_int_argument(s->task.id);
    /* clang-format off */
    asm {
        .set noreorder
        MOV R15, R6
        MOV R6, end_sp
        MOV R15, R5
        MOV R5, start_sp
        .set reorder
    }
    /* clang-format on */
    end = (Vec3 *)(end_sp + 2 * sizeof(int));
    hits = &s->hits;
    start = (Vec3 *)(start_sp + 2 * sizeof(int) + sizeof(Vec3));
    segment_call()(s->segment, start, end, hits);

    /* pop the task ID and mask */
    pop_segment_arguments();
#else
    register_segment(s->segment, start, end, &s->hits, s->task.id, 99);
#endif
}

void REGISTER_GROUND_SEGMENT(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    EnemyTask *enemy = s->enemy;
    Vec3 start, end;

    if (enemy->speed != 0.0F || enemy->vertical_speed != 0.0F) {
        start = enemy->position;
        end = s->next_position;
        start.y += PROBE_RISE;
        end.y -= PROBE_DROP;
        register_squad_segment(s, &start, &end);
    } else {
        s->hits = 0;
    }
}
