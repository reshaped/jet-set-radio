#include "sound/ambient_sound.h"
#include "timing.h"
#include "stages/view.h"
#include "event/attract.h"
#include "stages/group.h"
#include "system/member_offset.h"
#include "sound/ambient_source.h"
#include "sound/effect_call.h"

/* update_ambient_sound walks the sources once every AMBIENT_PERIOD ticks, 3
 * seconds */
enum { AMBIENT_PERIOD = 3 * GAME_TICKS_PER_SECOND };

/* EFFECT_SLOT is owner's effects[i], and SOURCE_FIELD is field of
 * ambient_sources[i]. EFFECT_SLOT reads the caller's owner, effects_offset and
 * slot_offset, and SOURCE_FIELD its source_offset. effects_offset is the
 * offset of StageGroupTask's effects. slot_offset and source_offset are i's
 * byte offsets in the two arrays */
#define EFFECT_SLOT                                                            \
    (*(Task **)((char *)(StageGroupTask *)owner + effects_offset + slot_offset))
#ifdef __MWERKS__
#define SOURCE_FIELD(type, field)                                              \
    (*(type *)((char *)&ambient_sources[0].field + source_offset))
#else
#define SOURCE_FIELD(type, field)                                              \
    (ambient_sources[source_offset / sizeof(AmbientSource)].field)
#endif

void update_ambient_sound(Task *owner)
{
    if (queue_busy) {
        return;
    }

    if (!find_task(TASK_HUD_ROOT)) {
        int i, slot_offset, effects_offset;

        effects_offset = MEMBER_OFFSET(StageGroupTask, effects);
        i = 0;
        slot_offset = i;
        do {
            if (EFFECT_SLOT) {
                delete_task(EFFECT_SLOT);
                EFFECT_SLOT = 0;
                ambient_timer = 0;
            }
            ++i;
            slot_offset += sizeof(Task *);
        } while (i <= AMBIENT_SOURCE_COUNT - 1);
        return;
    }

    /* the port wraps ambient_timer, so it never overflows as the original's
     * can. both walk the sources on the same ticks */
#ifdef NONMATCHING
    ambient_timer = (ambient_timer + 1) % AMBIENT_PERIOD;
    if (ambient_timer == AMBIENT_PERIOD - 1) {
#else
    if (++ambient_timer % AMBIENT_PERIOD == AMBIENT_PERIOD - 1) {
#endif
        AmbientSource *source;
        int source_offset, slot_offset, effects_offset, i, channel;

        i = 0;
        /* &ambient_sources[i]: ((i << 1) + i) << 3 is i * 24, the size of an
         * AmbientSource */
        source = (AmbientSource *)((char *)&ambient_sources +
                                   (((i << 1) + (unsigned)i) << 3));
        effects_offset = MEMBER_OFFSET(StageGroupTask, effects);
        source_offset = i;
        slot_offset = i;
        channel = -1;
        do {
            if (camera_distance_squared(&source->position) <
                SOURCE_FIELD(float, distance_squared)) {
                if (!EFFECT_SLOT && !attract_playback) {
                    Task *effect;
#ifdef __MWERKS__
                    push_int_argument(channel);
                    push_int_argument(SOURCE_FIELD(int, sound));
                    effect = (Task *)effect_call()(EFFECT_POSITIONAL, owner,
                                                   &source->position,
                                                   SOURCE_FIELD(int, bank));
                    pop_argument_pair();
#else
                    effect = (Task *)play_effect(
                        EFFECT_POSITIONAL, owner, &source->position,
                        SOURCE_FIELD(int, bank), SOURCE_FIELD(int, sound),
                        channel);
#endif
                    EFFECT_SLOT = effect;
                }
                if (EFFECT_SLOT) {
                    if (((SoundEffect *)EFFECT_SLOT)->finished) {
                        delete_task(EFFECT_SLOT);
                        EFFECT_SLOT = 0;
                    } else {
                        position_effect((SoundEffect *)EFFECT_SLOT,
                                        &source->position);
                    }
                }
            } else if (EFFECT_SLOT) {
                delete_task(EFFECT_SLOT);
                EFFECT_SLOT = 0;
            }
            ++i;
            ++source;
            source_offset += sizeof(AmbientSource);
            slot_offset += sizeof(Task *);
        } while (i <= AMBIENT_SOURCE_COUNT - 1);
    }
}
