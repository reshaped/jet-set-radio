#include "graffiti/graffiti_menu.h"

int start_graffiti_scan(int drive)
{
#ifdef NONMATCHING
    GraffitiReader *reader = (GraffitiReader *)graffiti_reader;
    if (!reader || graffiti_port_index(drive) < 0 ||
        reader->state != GRAFFITI_READER_POLL) {
        return 0;
    }
#endif
    if (buIsReady(drive)) {
        ((GraffitiReader *)graffiti_reader)->drive = drive;
        ((GraffitiReader *)graffiti_reader)->state = GRAFFITI_READER_SCAN;
        ((GraffitiReader *)graffiti_reader)->done = 0;
        return 1;
    }
    return 0;
}
