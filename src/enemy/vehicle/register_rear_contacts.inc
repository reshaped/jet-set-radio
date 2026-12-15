/* the including source defines ActiveVehicle and REAR_OFFSETS, and names
 * this function REGISTER_REAR */
#include "system/member_offset.h"
#include "collision/segment_call.h"
#include "enemy/vehicle/rear_point.h"

#ifdef __MWERKS__
/* register the segment at byte offset displacement in v, once the caller
 * has pushed the mask and task ID. the hits go to contacts[1] of the
 * ActiveVehicle in R14. start and end are REGISTER_REAR's locals, in
 * LOCAL_POINT's slots 3 and 2 */
static inline void register_first_rear_probe(register ActiveVehicle *v,
                                             register unsigned displacement)
{
    register ActiveVehicle *owner;
    register char *sp;
    register unsigned offset;
    Vec3 *start, *end;
    Segment *probe;

    /* clang-format off */
    asm {
        .set noreorder
        MOV displacement, R0
        MOV R0, offset
        MOV R14, R7
        MOV R7, owner
        MOV R15, R6
        MOV R6, sp
        .set reorder
    }
    /* clang-format on */
    probe = *(Segment **)((char *)v + offset);
    end = (Vec3 *)(sp + 2 * sizeof(int) + 2 * sizeof(Vec3));
    start = LOCAL_POINT(start, 3);
    segment_call()(probe, start, end, &owner->contacts[1].hits);
    pop_argument_pair();
}
#endif

/* set rear from REAR_OFFSETS under the current matrix. contacts[1] then
 * probes from REAR_PROBE_RISE above rear[0] to REAR_PROBE_DROP below
 * height[0]. contacts[2] does the same for rear[1]. unlike REGISTER_VEHICLE,
 * REGISTER_REAR never raises a start to its height */
void REGISTER_REAR(ActiveVehicle *v)
{
    Vec3 start, end, first, second;

    if (v->driver->enemy->flags & ENEMY_WAIT_PATH) {
        return;
    }
    transform_points(REAR_OFFSETS, v->rear, 2);

    first = v->rear[0];
    start = first;
    end = first;
    end.y = v->height[0];
    start.y += REAR_PROBE_RISE;
    end.y -= REAR_PROBE_DROP;
#ifdef __MWERKS__
    push_int_argument(3);
    push_int_argument(v->task.id);
    register_first_rear_probe(
        v, MEMBER_OFFSET(ActiveVehicle, contacts[1].segment));
#else
    register_segment(v->contacts[1].segment, &start, &end, &v->contacts[1].hits,
                     v->task.id, 3);
#endif

    copy_rear_point(&second, &v->rear[1]);
    start = second;
    end = second;
    end.y = v->height[1];
    start.y += REAR_PROBE_RISE;
    end.y -= REAR_PROBE_DROP;
    REGISTER_LOCAL_SEGMENT(v->contacts[2].segment, LOCAL_POINT(start, 3),
                           LOCAL_POINT(end, 2), &v->contacts[2].hits,
                           v->task.id, 3);
}
