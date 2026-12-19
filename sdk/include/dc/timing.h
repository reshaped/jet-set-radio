#ifndef DC_TIMING_H
#define DC_TIMING_H

typedef enum {
    TIMING_OFF,
    TIMING_READY,
    TIMING_VISIBILITY,
    TIMING_MODIFIER,
    TIMING_PROJECT,
    TIMING_MATERIALS,
    TIMING_STRIPS,
    TIMING_PREPARE,
    TIMING_RESIDENCY,
    TIMING_WORLD,
    TIMING_COUNT
} TimingPhase;

#if defined(DREAMCAST) && !defined(__sh__)
/* Standalone host tests of Ninja have no frame meter. */
static inline TimingPhase timing_begin(TimingPhase phase)
{
    (void)phase;
    return TIMING_OFF;
}

static inline void timing_end(TimingPhase previous)
{
    (void)previous;
}
#else
/* Start at a tree, a modifier or the flip callback. Ninja's shared
 * projection and strip routines also draw actors and menu models. */
extern TimingPhase timing_phase;
TimingPhase timing_change(TimingPhase next);

/* Pass the returned phase to timing_end on every exit. A child suspends
 * its parent, so each timer count belongs to just one phase. */
static inline TimingPhase timing_begin(TimingPhase phase)
{
    if (timing_phase == TIMING_OFF ||
        (timing_phase == TIMING_READY && phase != TIMING_VISIBILITY &&
         phase != TIMING_MODIFIER && phase != TIMING_PREPARE)) {
        return TIMING_OFF;
    }
    return timing_change(phase);
}

static inline void timing_end(TimingPhase previous)
{
    if (previous != TIMING_OFF) {
        timing_change(previous);
    }
}
#endif

#endif
