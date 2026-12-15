#include "sound/adx.h"
#include "sound/stream.h"

/* return 1 once ADX has decoded enough of a started stream to play it */
int stream_ready_to_play(StreamPort *port)
{
    return ADXT_IsReadyPlayStart(port->handle);
}

/* with wait 1, ADX decodes a started stream and holds it before its first
 * sample. with wait 0 the stream plays */
void set_stream_wait(StreamPort *port, int wait)
{
    ADXT_SetWaitPlayStart(port->handle, wait);
}
