#ifndef JGR_AREA_SPAWN_CALL_H
#define JGR_AREA_SPAWN_CALL_H

#include "stages/stage_time.h"
#include "task/create_call.h"
#include "object/area_effects.h"

/* the slot at byte offset into parent->slots. each caller computes the
 * offset once, and reads the slot through it again at every use */
static inline Task *effect_slot(EffectParent *parent, unsigned offset)
{
    return *(Task **)((char *)&parent->slots + offset);
}

#endif
