#include "sound/adx.h"
#include "sound/stream.h"

#ifdef __MWERKS__
/* CodeWarrior's arm declares strlen itself, with an unsigned int result.
 * the port takes <string.h>'s */
unsigned int strlen(const char *s);
#else
#include <string.h>
#endif

int queue_stream(StreamPort *port, StreamFile *file)
{
    unsigned length;
    int result = 0;
    if (port && file) {
        length = strlen(file->name);
        if (length > STREAM_NAME_MAX) {
            goto too_long;
        }
        ADXT_EntryFname(port->handle, file->name);
        result = 1;
    }
    return result;
too_long:
    return length;
}

int set_stream_queue_loop(StreamPort *port, int loop)
{
    int result = 0;
    if (port) {
        ADXT_SetSeamlessLpFlg(port->handle, loop);
        result = 1;
    }
    return result;
}

unsigned stream_clock_step(SoundDriver *driver)
{
    return driver->ticks % STREAM_CLOCK_STEPS;
}

int start_stream(StreamPort *port, StreamFile *file, int source)
{
    unsigned length;
    int result = 0;
    if (port && file) {
        switch (source) {
        case STREAM_FILENAME: {
            length = strlen(file->name);
            if (length > STREAM_NAME_MAX) {
                goto too_long;
            }
            ADXT_StartFname(port->handle, file->name);
            result = 1;
            break;
        }
        case STREAM_AFS:
            ADXT_StartAfs(port->handle, file->partition, file->id);
            result = 1;
            break;
        case STREAM_QUEUE:
            ADXT_StartSeamless(port->handle);
            result = 1;
            break;
        }
    }
    return result;
too_long:
    return length;
}
