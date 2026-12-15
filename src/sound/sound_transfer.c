#include "sound/driver.h"
#include "sound/effects.h"

int sound_transfer_finished(SDMEMBLK *block)
{
    /* low is the status's first byte, its low byte on the little-endian SH-4 */
    union {
        unsigned value;
        unsigned char low;
    } status;
    if (block) {
#ifdef NONMATCHING
        status.value = 0;
        sound_result = sdMemBlkGetStat(*block, &status.value);
        return sound_result == 0 && (unsigned char)status.low == 1;
#else
        sound_result = sdMemBlkGetStat(*block, &status.value);
        return (unsigned char)status.low == 1;
#endif
    }
    /* for a null block the original falls off its end, returning no value */
#ifndef __MWERKS__
    return 0;
#endif
}
