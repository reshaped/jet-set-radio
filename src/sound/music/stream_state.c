#include "sound/adx.h"
#include "sound/stream.h"

void reset_stream(StreamState *state)
{
    state->state = 0;
    state->status = -1;
    state->has_time_sample = -1;
    state->sample = 0;
    state->remaining = 0;
    state->volume = -1;
    state->reserved[0] = -1;
    state->reserved[1] = -1;
    state->reserved[2] = -1;
    state->reserved[3] = -1;
}

int get_stream_time(StreamPort *port, int *status, int *count, int *sample,
                    int *left)
{
    int scale, length;
    if (port) {
        *status = ADXT_GetStat(port->handle);
        if (*status >= ADX_HEADER_READY) {
            ADXT_GetTime(port->handle, count, &scale);
            length = ADXT_GetNumSmpl(port->handle);
#ifdef NONMATCHING
            /* the port returns 0 for a length of 0 or less. the original
             * divides by it */
            if (length <= 0) {
                return 0;
            }
#endif
            *sample = *count % length;
            *left = length - *sample;
            return 1;
        }
    }
    return 0;
}

/* return 1 for a stopped or ended stream. for any other stream, return 1
 * only while its input holds at least the sectors ADXT_SetReloadSct set */
int stream_buffer_safe(StreamPort *port)
{
    int status = ADXT_GetStat(port->handle);
    if (status != ADX_STOPPED && status != ADX_ENDED &&
        !ADXT_IsIbufSafety(port->handle)) {
        return 0;
    }
    return 1;
}
