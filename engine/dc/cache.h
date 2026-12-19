#ifndef DC_CACHE_H
#define DC_CACHE_H

#include "readout.h"

/* The two parts of an update share an event pair and count as one sample. */
enum CachePhase { CACHE_UPDATE, CACHE_DRAW, CACHE_UPDATE_TAIL };
void cache_begin(enum CachePhase phase);
void cache_end(enum CachePhase phase);
/* put the mean counts since the last sample in sample's update_cache and
 * draw_cache, and start a new sample */
void cache_sample(ReadoutSample *sample);
/* give the counters back the controls they had before the first cache_begin,
 * and clear the counts */
void cache_reset(void);

#endif
