#include "collision/body_model.h"
#include "collision/query.h"
#include "collision/motion_call.h"
#include "enemy/tank/tank.h"
#include "collision/segment_call.h"

/* within REGISTER_RANGE of the skater, a tank registers its collision
 * shapes */
#define REGISTER_RANGE 50.0F
/* out to UPDATE_RANGE, a tank moves its shapes but doesn't register them */
#define UPDATE_RANGE 70.0F

/* each corner's ground segment runs from PROBE_RISE above the corner to
 * PROBE_DROP below it */
#define PROBE_RISE 8
#define PROBE_DROP 2

void check_tank_contacts(Tank *tank)
{
    Vec3 start, end;
    unsigned i;
#if defined(__MWERKS__) && __MWERKS__ == 0x2201
    unsigned corner;
    register char *base;
    unsigned slot;
    int hit_offset;
    int segment_offset;
#endif

    if (tank->point.flags & (ENEMY_WAIT_PATH | ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (tank->point.distance < REGISTER_RANGE) {
        /* a stopped tank moves its body and registers its collision group.
         * it skips the ground probes */
        if (tank->point.speed == 0.0F) {
            refresh_body_position(tank->body);
            {
                int offset = MEMBER_OFFSET(Tank, hits);
                REGISTER_MOTION(collision_call, tank->collision, tank->pose, 0,
                                (Hit **)((char *)tank + offset), tank->task.id);
            }
            tank->hits = 0;
            return;
        }
        {
            int offset = MEMBER_OFFSET(Tank, pose);
            REGISTER_MOTION(body_call, tank->body,
                            *(Motion **)((char *)tank + offset), 0, &tank->hits,
                            tank->task.id);
        }
        update_collision_motion(tank->collision, tank->pose, 0, 0);
    } else if (tank->point.distance < UPDATE_RANGE) {
        refresh_body_position(tank->body);
        update_collision_motion(tank->collision, tank->pose, 0, 0);
        tank->hits = 0;
    } else {
        tank->hits = 0;
    }

    /* each corner registers a ground probe through it, whose hits
     * read_tank_contacts reads the next tick */
    i = 0;
#if defined(__MWERKS__) && __MWERKS__ == 0x2201
    slot = i * sizeof(Segment *);
    hit_offset = MEMBER_OFFSET(Tank, segment_hits);
    base = (char *)tank + slot;
    segment_offset = MEMBER_OFFSET(Tank, segments);
    corner = i;
    do {
        start = end = *(Vec3 *)((char *)tank->corners + corner);
        start.y += PROBE_RISE;
        end.y -= PROBE_DROP;
        /* this arm passes start and end by their stack slots. above the two
         * pushed ints lie three Vec3 slots: the chained assignment's copy,
         * then end, then start */
        push_int_argument(3);
        push_int_argument(tank->task.id);
        {
            register char *owner;
            register unsigned index = slot;
            char *low, *high, *object;
            Segment *segment;
            Hit **out;

            /* clang-format off */
            asm {
                .set noreorder
                MOV base, R7
                MOV R7, owner
                MOV R15, R6
                MOV R6, base
            }
            /* clang-format on */
            low = base;
            high = (char *)segment_local(0);
            object = (char *)tank + segment_offset;
            /* clang-format off */
            asm {
                MOV index, R0
                MOV R0, index
                .set reorder
            }
            /* clang-format on */
            segment = *(Segment **)(object + index);
            out = (Hit **)(owner + hit_offset);
            base = owner;
            segment_call()(segment,
                           (Vec3 *)(high + 2 * sizeof(int) + 2 * sizeof(Vec3)),
                           (Vec3 *)(low + 2 * sizeof(int) + sizeof(Vec3)), out);
        }
        pop_argument_pair();
        ++i;
        corner += sizeof(Vec3);
        base += sizeof(Hit *);
        slot += sizeof(Segment *);
    } while (i < 4);
#else
    do {
        start = end = tank->corners[i];
        start.y += PROBE_RISE;
        end.y -= PROBE_DROP;
        register_segment(tank->segments[i], &start, &end,
                         &tank->segment_hits[i], tank->task.id, 3);
        ++i;
    } while (i < 4);
#endif
}
