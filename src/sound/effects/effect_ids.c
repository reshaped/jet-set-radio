#pragma opt_common_subs off
#include "task/task.h"
#include "sound/effect_ids.h"

enum { EFFECT_ID_FIRST = 669, EFFECT_ID_COUNT = 512 };
signed char effect_ids[EFFECT_ID_COUNT];

int allocate_effect_id(void)
{
    unsigned i = 0;
    /* @bug the original reads effect_ids[i] before it tests i. with every ID
     * taken, it reads the byte past the array */
#ifdef __MWERKS__
    while (effect_ids[i] && i < EFFECT_ID_COUNT)
#else
    while (i < EFFECT_ID_COUNT && effect_ids[i])
#endif
        ++i;
    if (i < EFFECT_ID_COUNT) {
        effect_ids[i] = 1;
        return i + EFFECT_ID_FIRST;
    }
    for (;;) {
    }
}

void free_effect_id(unsigned id)
{
    unsigned i = id + (-EFFECT_ID_FIRST);
    if (i < EFFECT_ID_COUNT) {
        effect_ids[i] = 0;
    }
}

void reset_effect_ids(void)
{
    unsigned i;
    for (i = 0; i < EFFECT_ID_COUNT; ++i) {
        if (effect_ids[i]) {
            find_task(i + EFFECT_ID_FIRST);
            for (;;) {
            }
        }
        effect_ids[i] = 0;
    }
}
