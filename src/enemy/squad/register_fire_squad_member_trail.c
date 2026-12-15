#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

#include "draw/matrix.h"
#include "enemy/fire_squad/trail.h"
#include "collision/motion_call.h"
#include "collision/segment_call.h"

#ifdef __MWERKS__
static inline float trail_rate(register const float *address)
{
    register float value;
    /* clang-format off */
    asm {
        FMOV.S @address, FR1
        FMOV FR1, value
    }
    /* clang-format on */
    return value;
}

static inline float read_scale(register const float *address)
{
    register float value;
    /* clang-format off */
    asm { FMOV.S @address, value }
    /* clang-format on */
    return value;
}
#endif

void register_fire_squad_member_trail(FireSquadTrail *trail)
{
#ifdef __MWERKS__
    /* CodeWarrior's arm, for the original's bytes, walks the arrays by
     * byte offsets from trail. offset is sample i's offset into scales,
     * bodies and hits, whose items are all 4 bytes. point is trail plus
     * sample i's offset into points */
    int i;
    unsigned offset;
    unsigned point;
    char *slot;
    unsigned bodies;
    unsigned rates_offset;
    float scale, rate, count;
    const float *rate_ptr;

    /* clang-format off */
    asm { .set noreorder }
    /* clang-format on */
    rates_offset = MEMBER_OFFSET(FireSquadTrail, rates);
    rate_ptr = *(float **)((char *)trail + rates_offset) + 1;
    slot = (char *)trail;
    rate = trail_rate(rate_ptr);
    i = trail->last;
    scale = rate;
    point = (unsigned)i;
    point <<= 1;
    point += i;
    offset = i * sizeof(float);
    point *= sizeof(float);
    /* clang-format off */
    asm { .set reorder }
    /* clang-format on */
    count = (float)i;
    bodies = MEMBER_OFFSET(FireSquadTrail, bodies);
    point += (unsigned)trail;
    slot += offset;
    scale *= count;
    scale += rate;
#else
    int i = trail->last;
    float scale = trail->rates[1] * i + trail->rates[1];
#endif

    while (i >= trail->first) {
#ifdef __MWERKS__
        enum { scales_field = MEMBER_OFFSET(FireSquadTrail, scales) };
        float size;
        register unsigned disp;
        const float *pos;
        /* clang-format off */
        asm { MOV.L scales_field, R0 }
        asm { MOV R0, disp } /* clang-format on */
        pos = (float *)((char *)trail + disp + offset);
        size = read_scale(pos);
        size *= scale;
#define TRAIL_POINT (Vec3 *)(point + MEMBER_OFFSET(FireSquadTrail, points))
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
            body_call()(*(CollisionBody **)((char *)trail + bodies + offset), 0,
                        0, (Hit **)(slot + MEMBER_OFFSET(FireSquadTrail, hits)),
                        trail->task.id);
            pop_argument();
        }
#else
        register_body_motion(trail->bodies[i], 0, 0, &trail->hits[i],
                             trail->task.id, 0);
#endif
        njPopMatrixEx();
#ifdef __MWERKS__
        scale -= (*(float **)((char *)trail + rates_offset))[1];
        offset -= sizeof(float);
        point -= sizeof(Vec3);
        slot -= sizeof(Hit *);
#else
        scale -= trail->rates[1];
#endif
        --i;
    }
#undef TRAIL_POINT

    /* the segment from the source to points[last] registers every third
     * tick. check_fire_squad_member_trail reads its hit and sets timer back to
     * 0 once timer reaches 3 */
    if (++trail->timer < FIRE_TRAIL_SEGMENT_TICKS) {
        return;
    }
    i = trail->last;
#ifdef __MWERKS__
    REGISTER_SEGMENT(trail->segment, trail->source->position,
                     (Vec3 *)((char *)vec_at(trail, i) +
                              MEMBER_OFFSET(FireSquadTrail, points)),
                     &trail->segment_hit, trail->task.id, 3);
#else
    register_segment(trail->segment, trail->source->position, &trail->points[i],
                     &trail->segment_hit, trail->task.id, 3);
#endif
}
