#include "sound/effects.h"

void set_effect_slot(int kind, int index, int value)
{
    EffectsTask *task = (EffectsTask *)find_task(EFFECTS_TASK);
    if (task) {
        if (kind == SLOT_SHOT) {
#ifdef NONMATCHING
            if (index >= 0 && index < SHOT_BANK_COUNT) {
                task->shot_banks[index] = value;
            }
#else
            task->shot_banks[index] = value;
#endif
        } else if (kind == SLOT_MIDI) {
#ifdef NONMATCHING
            if (index >= 0 && index < MIDI_BANK_COUNT) {
                task->midi_banks[index] = value;
            }
#else
            task->midi_banks[index] = value;
#endif
        }
    }
}
