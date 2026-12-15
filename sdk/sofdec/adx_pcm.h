#ifndef ADX_PCM_H
#define ADX_PCM_H

#include <sg_xpt.h>

/* the 16-bit sample of x, a sample times 65536. x outside int's range gives
 * 32767 or -32768, as the SH-4's FTRC saturates */
static inline Sint16 adx_q16_to_pcm(Float x)
{
    if (x >= 2147483648.0F) {
        return 32767;
    }
    if (x <= -2147483648.0F) {
        return -32768;
    }
    return (Sint16)((int)x >> 16);
}

#endif
