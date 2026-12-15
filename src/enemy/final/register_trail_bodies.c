#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

#include "draw/matrix.h"
#include "enemy/final/stagelast_trail.h"
#include "collision/motion_call.h"
#include "collision/segment_call.h"

void register_trail_bodies(Trail *trail)
{
#ifdef __MWERKS__
    /* this arm builds the original's code. offset steps through scales
     * and bodies alike, whose elements are both 4 bytes on SH-4 */
    int i;
    unsigned offset;
    unsigned point;
    char *slot;
    unsigned hit_offset;
    unsigned bodies_offset;
    float scale, initial, rate;

    /* .set noreorder keeps the next three statements in the order written */
    /* clang-format off */
    asm { .set noreorder }
    /* clang-format on */
    slot = (char *)trail;
    i = trail->last;
    rate = TRAIL_GROWTH;
    /* clang-format off */
    asm { .set reorder }
    /* clang-format on */
    initial = TRAIL_SCALE;
    scale = (float)i;
    point = (unsigned)i;
    point <<= 1;
    point += i;
    offset = i * sizeof(float);
    point *= sizeof(float);
    scale *= rate;
    hit_offset = MEMBER_OFFSET(Trail, hits);
    point += (unsigned)trail;
    bodies_offset = MEMBER_OFFSET(Trail, bodies);
    scale += initial;
    slot += offset;
#else
    int i = trail->last;
    float scale = i * TRAIL_GROWTH + TRAIL_SCALE;
#endif

    while (i >= trail->first) {
#ifdef __MWERKS__
        enum { scales_field = MEMBER_OFFSET(Trail, scales) };
        float size;
        register unsigned disp;
        /* clang-format off */
        asm { MOV.L scales_field, R0 }
        asm { MOV R0, disp } /* clang-format on */
        size = *(float *)((char *)trail + disp + offset) * scale;
#define TRAIL_POINT (Vec3 *)(point + MEMBER_OFFSET(Trail, points))
#else
        float size = trail->scales[i] * scale;
#define TRAIL_POINT (&trail->points[i])
#endif
        njPushMatrixEx();
        njTranslateEx(TRAIL_POINT);
        scale_matrix(size, size, size);
#ifdef __MWERKS__
        {
            push_points(0);
            body_call()(
                *(CollisionBody **)((char *)trail + bodies_offset + offset), 0,
                0, (Hit **)(slot + hit_offset), trail->task.id);
            pop_argument();
        }
#else
        register_body_motion(trail->bodies[i], 0, 0, &trail->hits[i],
                             trail->task.id, 0);
#endif
        njPopMatrixEx();
#ifdef __MWERKS__
        scale -= TRAIL_GROWTH;
        offset -= sizeof(float);
        point -= sizeof(Vec3);
        slot -= sizeof(Hit *);
#else
        scale -= TRAIL_GROWTH;
#endif
        --i;
    }
#undef TRAIL_POINT

    if (++trail->timer < TRAIL_SEGMENT_TICKS) {
        return;
    }
    i = trail->last;
#ifdef __MWERKS__
    REGISTER_SEGMENT(
        trail->segment, trail->source->position,
        (Vec3 *)((char *)vec_at(trail, i) + MEMBER_OFFSET(Trail, points)),
        &trail->segment_hit, trail->task.id, 3);
#else
    register_segment(trail->segment, trail->source->position, &trail->points[i],
                     &trail->segment_hit, trail->task.id, 3);
#endif
}
