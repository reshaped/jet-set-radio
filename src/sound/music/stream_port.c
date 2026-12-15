#include "sound/adx.h"
#include "sound/stream.h"

int stop_stream_port(StreamPort *port)
{
    int result = 0;
    if (port) {
        ADXT_GetStat(port->handle);
        ADXT_Stop(port->handle);
        result = 1;
    }
    return result;
}

int set_stream_volume(StreamPort *port, int volume)
{
    int result = 0;
    if (port) {
        ADXT_SetOutVol(port->handle, volume);
        result = 1;
    }
    return result;
}

int set_stream_pan(StreamPort *port, int channel, int pan)
{
    int result = 0;
    if (port) {
        ADXT_SetOutPan(port->handle, channel, pan);
        result = 1;
    }
    return result;
}

int pause_stream(StreamPort *port, unsigned paused)
{
    int result = 0;
    if (port && paused <= 1) {
        ADXT_Pause(port->handle, paused);
        result = 1;
    }
    return result;
}
