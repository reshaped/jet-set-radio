#include "sound/adx.h"
#include "sound/resources.h"
#include "system/vertex_buffer.h"

enum {
    STREAM_CHANNELS = 2,
    STREAM_WORK_AREAS = 4,
    /* the SDK's ADXT_RMODE_REPLAY. ADX replays a stream whose input runs
     * short or fails to read. it stops one whose count of decoded samples
     * stands still */
    ADX_RECOVER_REPLAY = 2
};

/* the work areas lie end to end from 0x8ce50000. the loop opens a port in
 * each of the first STREAM_PORT_COUNT of them. nothing reads the fourth
 * area's entries */
void open_stream_ports(void)
{
    void *work[STREAM_WORK_AREAS];
    int sizes[STREAM_WORK_AREAS], sectors[STREAM_WORK_AREAS];
    int i;

    work[0] = (void *)STREAM_WORK_ADDRESS;
    work[1] = (void *)0x8cea18c4;
    work[2] = (void *)0x8ceda988;
    work[3] = (void *)0x8cef720c;
    sizes[0] = 0x518c4;
    sizes[1] = 0x390c4;
    sizes[2] = 0x1c884;
    sizes[3] = 0x458c4;
    sectors[0] = 130;
    sectors[1] = 91;
    sectors[2] = 45;
    sectors[3] = 111;

    if (!streams_active) {
        for (i = 0; i < (long)STREAM_PORT_COUNT; ++i) {
            streams[i].handle = ADXT_Create(STREAM_CHANNELS, work[i], sizes[i]);
            streams[i].reserved = 0;
            ADXT_SetReloadSct(streams[i].handle, sectors[i]);
            ADXT_SetAutoRcvr(streams[i].handle, ADX_RECOVER_REPLAY);
        }
        streams_active = 1;
    }
}
