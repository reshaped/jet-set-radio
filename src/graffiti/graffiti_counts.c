#include "graffiti/graffiti_reader.h"

void init_graffiti_list(GraffitiFileList *list)
{
    list->count = -1;
}

void reset_graffiti_list(GraffitiFileList *list)
{
    list->count = -1;
}

#pragma opt_strength_reduction off
#pragma opt_propagation off
#ifdef NONMATCHING
int graffiti_port_index(int drive)
#else
static int graffiti_port_index(int drive)
#endif
{
    int i, offset;
    i = 0;
    if (i < GRAFFITI_PORTS) {
        offset = i;
        do {
            if (GRAFFITI_DRIVE(offset) == drive) {
                return i;
            }
            offset += sizeof(int);
            i++;
        } while (i < GRAFFITI_PORTS);
    }
    /* @bug the original returns no value for a drive that no port serves */
#ifndef __MWERKS__
    return -1;
#endif
}
#pragma opt_strength_reduction reset
#pragma opt_propagation reset

#define COUNT(type, field)                                                     \
    GRAFFITI_PORT_FIELD(type, (GraffitiReader *)graffiti_reader, field,        \
                        graffiti_port_index(drive) * sizeof(GraffitiPort))

#pragma opt_common_subs off
int count_graffiti_entries(int drive, int type)
{
    int count;
#ifdef NONMATCHING
    GraffitiReader *reader = (GraffitiReader *)graffiti_reader;
    int slot = graffiti_port_index(drive);
    GraffitiPort *port;
    if (!reader || slot < 0 || slot >= GRAFFITI_PORTS) {
        return -1;
    }
    port = &reader->ports[slot];
    switch (type) {
    case GRAFFITI_FILE_SMALL:
        count = port->small.count;
        break;
    case GRAFFITI_FILE_LARGE:
        count = port->large.count;
        break;
    case GRAFFITI_FILE_XLARGE:
        count = port->xlarge.count;
        break;
    case GRAFFITI_FILE_DREAMKEY:
        count = port->dreamkey.count;
        break;
    case GRAFFITI_FILE_TOTAL:
        count = port->small.count + port->large.count + port->xlarge.count;
        break;
    case GRAFFITI_CUSTOM_SMALL:
        count = port->custom_flags[0];
        break;
    case GRAFFITI_CUSTOM_LARGE:
        count = port->custom_flags[1];
        break;
    case GRAFFITI_CUSTOM_XLARGE:
        count = port->custom_flags[2];
        break;
    case GRAFFITI_FILE_NETWORK:
        count = port->network;
        break;
    default:
        count = -1;
        break;
    }
    return count;
#else
    switch (type) {
    case GRAFFITI_FILE_SMALL:
        count = COUNT(int, small.count);
        break;
    case GRAFFITI_FILE_LARGE:
        count = COUNT(int, large.count);
        break;
    case GRAFFITI_FILE_XLARGE:
        count = COUNT(int, xlarge.count);
        break;
    case GRAFFITI_FILE_DREAMKEY:
        count = COUNT(int, dreamkey.count);
        break;
    case GRAFFITI_FILE_TOTAL:
        count = COUNT(int, small.count) + COUNT(int, large.count) +
                COUNT(int, xlarge.count);
        break;
    case GRAFFITI_CUSTOM_SMALL:
        count = COUNT(signed char, custom_flags[0]);
        break;
    case GRAFFITI_CUSTOM_LARGE:
        count = COUNT(signed char, custom_flags[1]);
        break;
    case GRAFFITI_CUSTOM_XLARGE:
        count = COUNT(signed char, custom_flags[2]);
        break;
    case GRAFFITI_FILE_NETWORK:
        count = COUNT(signed char, network);
        break;
    default:
        count = -1;
        break;
    }
    return count;
#endif
}
