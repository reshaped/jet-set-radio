#ifndef DC_CACHE_H
#define DC_CACHE_H

#include "readout.h"

/* start and end the cache page's counts for an update or a picture. draw is
 * 0 for an update and 1 for a picture */
void cache_begin(int draw);
void cache_end(int draw);
/* put the mean counts since the last sample in sample's update_cache and
 * draw_cache, and start a new sample */
void cache_sample(ReadoutSample *sample);
/* give the counters back the controls they had before the first cache_begin,
 * and clear the counts */
void cache_reset(void);

#endif
