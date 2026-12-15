#include "sound/adx.h"
#include "sound/resources.h"

#pragma opt_propagation off
#pragma opt_common_subs off
#pragma opt_strength_reduction off
void close_stream_ports(void)
{
    int i, offset;
    if (streams_active) {
        i = 0;
        if (i < (long)STREAM_PORT_COUNT) {
            /* the loop spells &streams[i] by hand, as i * 12 bytes past
             * streams. a StreamPort is 12 bytes */
            offset = ((i << 1) + (unsigned)i) * 4;
            do {
                ADXT_Stop(((StreamPort *)((char *)streams + offset))->handle);
                ADXT_Destroy(
                    ((StreamPort *)((char *)streams + offset))->handle);
                ++i;
                offset += sizeof(StreamPort);
            } while (i < (long)STREAM_PORT_COUNT);
        }
        streams_active = 0;
    }
}
