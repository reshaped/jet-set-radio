#include "enemy/tank/effect.h"
#include "collision/contact.h"
#include "system/member_offset.h"

/* mark_impact's asm stores TANK_EFFECT_IMPACT, spelled as its value */
#define IMPACT_STATE 2
/* a shot that hits nothing for two seconds is deleted without an impact */
#ifdef JGR_PAL50
#define FLIGHT_TICKS 50
#else
#define FLIGHT_TICKS 60
#endif

#ifdef __MWERKS__
static inline void save_position(register Vec3 *out, register Vec3 *pos)
{
    /* clang-format off */
    asm {
        MOV.L @pos, R3
        MOV out, R5
        MOV.L @(4,pos), R2
        MOV.L R3, @R5
        MOV.L R2, @(4,R5)
        MOV.L @(8,pos), R2
        MOV.L R2, @(8,R5)
    }
    /* clang-format on */
}

static inline void mark_impact(register Task *task)
{
    register unsigned offset = MEMBER_OFFSET(TankEffect, state);
    /* clang-format off */
    asm {
        MOV IMPACT_STATE, R2
        MOV offset, R0
        MOV.L R2, @(R0, task)
    }
    /* clang-format on */
}

static inline void set_contact_point(register Vec3 *out, register Vec3 *hit)
{
    /* clang-format off */
    asm {
        MOV hit, R5
        MOV out, R6
        MOV.L @R5, R4
        MOV.L @(4,R5), R3
        MOV.L R4, @R6
        MOV.L R3, @(4,R6)
        MOV.L @(8,R5), R3
        MOV.L R3, @(8,R6)
    }
    /* clang-format on */
}

static inline int advance_ticks(register Task *task)
{
    register unsigned offset = MEMBER_OFFSET(TankEffect, ticks);
    register int ticks;
    /* clang-format off */
    asm {
        MOV.L @(offset, task), R4
        MOV R4, R3
        ADD 1, R3
        MOV.L R3, @(offset, task)
        MOV R4, ticks
    }
    /* clang-format on */
    return ticks;
}

static inline int max_age(void)
{
    register int limit;
    /* clang-format off */
    asm {
        MOV FLIGHT_TICKS, R2
        MOV R2, limit
    }
    /* clang-format on */
    return limit;
}

#else
#define save_position(out, pos) (*(out) = *(pos))
#define set_contact_point(out, hit) (*(out) = *(hit))
#define mark_impact(task) (((TankEffect *)task)->state = IMPACT_STATE)
#define advance_ticks(task) (((TankEffect *)task)->ticks++)
#define max_age() FLIGHT_TICKS
#endif

void update_tank_effect_flight(Task *task)
{
    TankEffect *effect = (TankEffect *)task;
    Vec3 previous;

    save_position(&previous, &effect->position);
    if (effect->segment_hits) {
        SegmentHit *hit = effect->segment_hits->data;
        set_contact_point(&effect->position, &hit->point);
        mark_impact(task);
    } else if (effect->body_hits) {
        mark_impact(task);
    } else {
        move_tank_effect(task);
        register_segment(effect->segment, &previous, &effect->position,
                         &effect->segment_hits, task->id, 3);
        if (advance_ticks(task) > max_age()) {
            delete_task(task);
        }
    }
}
