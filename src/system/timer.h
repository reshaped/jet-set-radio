#ifndef JGR_SYSTEM_TIMER_H
#define JGR_SYSTEM_TIMER_H

/* syTmrGetCount's count rises 781250 times a second and wraps at 32 bits.
 * syTmrDiffCount's end - start survives a wrap, so take the difference before
 * syTmrCountToMicro converts it */
unsigned syTmrGetCount(void);
unsigned syTmrDiffCount(unsigned start, unsigned end);
unsigned syTmrCountToMicro(unsigned count);

#endif
