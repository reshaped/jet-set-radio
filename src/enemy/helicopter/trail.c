/* from its impact on, a shot's position no longer moves. each tick writes
 * it as trail's newest sample. a second after the impact, every sample
 * holds that point. helicopter_effect_expire then deletes the shot */
#include "timing.h"
#include "enemy/helicopter/effect.h"
#include "enemy/enemy_impact.h"

/* &(e)->trail[i], spelled in bytes */
#define TRAIL(e, i)                                                            \
    ((Vec3 *)((char *)(e)->trail + (((i) << 1) + (unsigned)(i)) * 4))

void helicopter_effect_impact(Task *task)
{
    HelicopterEffect *e = (HelicopterEffect *)task;

    e->state = HELICOPTER_EFFECT_EXPIRE;
    e->flags &= ~HELICOPTER_EFFECT_BODY_VISIBLE;
    advance_helicopter_trail(e);
    *TRAIL(e, e->index) = e->position;
    create_enemy_impact_effect(&e->position, e->type);
    e->timer = 0;
}

#define EFFECT(t) ((HelicopterEffect *)(t))

void helicopter_effect_expire(Task *task)
{
    if (++EFFECT(task)->timer >= GAME_TICKS_PER_SECOND) {
        delete_task(task);
    }
    advance_helicopter_trail(EFFECT(task));
    *TRAIL(EFFECT(task), EFFECT(task)->index) = EFFECT(task)->position;
}

void advance_helicopter_trail(HelicopterEffect *e)
{
    ++e->index;
    if (e->index >= HELICOPTER_TRAIL_SAMPLES) {
        e->index = 0;
    }
}
