#ifndef DC_METER_H
#define DC_METER_H

#include "readout.h"

/* start a tick at now, a syTmrGetCount count. shown is the pictures shown
 * so far. meter_begin takes samples while a page is up. it takes each at the
 * first tick half a second or more after the last. a change of page, of
 * smooth or of wide starts the counts over, as does reset. meter_sample
 * then returns null until the next sample */
void meter_begin(unsigned now, unsigned shown, int reset);
/* count a tick whose update took elapsed counts. hold is why it drew no
 * midpoint picture, or null, and split is nonzero if it drew one */
void meter_step(unsigned elapsed, const char *hold, int split);
/* Include deferred work in STEP. Only the part after release uses the
 * next picture's CPU budget. */
void meter_step_tail(unsigned elapsed, unsigned since_release);
/* add the sizes of the lists the picture just drawn holds */
void meter_lists(void);
/* count a picture's times, in syTmrGetCount counts. busy runs from the last
 * flip's return to this flip, plus ta, the transfer to the tile accelerator.
 * wait is the flip's time less ta */
void meter_picture(unsigned draw, unsigned busy, unsigned ta, unsigned render,
                   unsigned wait);
/* return the last sample, or null */
const ReadoutSample *meter_sample(void);

#endif
