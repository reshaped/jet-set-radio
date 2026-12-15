#include "graffiti/graffiti_reader.h"
#include "system/member_offset.h"

/* PORT, PORT_FIELD and ENTRY take backup_ports[drive] as drive's port, as
 * the original's code does. graffiti_port_index instead searches
 * backup_ports for drive. the two agree while each port serves the drive of
 * its own number */
#define PORT READER->ports[backup_ports[drive]]

/* the original takes the member's address in ports[0] before it adds the
 * port's offset */
#define PORT_FIELD(T, member)                                                  \
    (*(T *)((char *)&READER->ports[0].member +                                 \
            backup_ports[drive] * sizeof(GraffitiPort)))

/* index * sizeof(GraffitiEntry), spelled in shifts as the original's code
 * computes it */
#define ENTRY_OFFSET                                                           \
    (offset = (unsigned)index << 2, offset += index, offset << 3)
#define ENTRY(list)                                                            \
    (PORT_FIELD(int, list.count) > index                                       \
         ? (GraffitiEntry *)((char *)READER +                                  \
                             sizeof(GraffitiPort) * backup_ports[drive] +      \
                             ENTRY_OFFSET +                                    \
                             MEMBER_OFFSET(GraffitiReader,                     \
                                           ports[0].list.entries))             \
         : 0)

GraffitiEntry *get_graffiti_entry(int drive, int type, int index)
{
#ifdef NONMATCHING
    int slot = graffiti_port_index(drive);
    GraffitiPort *port;
    if (!READER || slot < 0 || slot >= GRAFFITI_PORTS) {
        return 0;
    }
    port = &READER->ports[slot];
    switch (type) {
    case GRAFFITI_FILE_SMALL:
        return (index >= 0 && index < port->small.count &&
                index < GRAFFITI_LIST_CAPACITY)
                   ? &port->small.entries[index]
                   : 0;
    case GRAFFITI_FILE_LARGE:
        return (index >= 0 && index < port->large.count &&
                index < GRAFFITI_LIST_CAPACITY)
                   ? &port->large.entries[index]
                   : 0;
    case GRAFFITI_FILE_XLARGE:
        return (index >= 0 && index < port->xlarge.count &&
                index < GRAFFITI_LIST_CAPACITY)
                   ? &port->xlarge.entries[index]
                   : 0;
    case GRAFFITI_FILE_DREAMKEY:
        return (index >= 0 && index < port->dreamkey.count &&
                index < GRAFFITI_LIST_CAPACITY)
                   ? &port->dreamkey.entries[index]
                   : 0;
    case GRAFFITI_CUSTOM_SMALL:
        return &port->custom[0];
    case GRAFFITI_CUSTOM_LARGE:
        return &port->custom[1];
    case GRAFFITI_CUSTOM_XLARGE:
        return &port->custom[2];
    default:
        return 0;
    }
#else
    unsigned offset;
    switch (type) {
    case GRAFFITI_FILE_SMALL:
        return ENTRY(small);
    case GRAFFITI_FILE_LARGE:
        return ENTRY(large);
    case GRAFFITI_FILE_XLARGE:
        return ENTRY(xlarge);
    case GRAFFITI_FILE_DREAMKEY:
        return ENTRY(dreamkey);
    case GRAFFITI_CUSTOM_SMALL:
        return &PORT.custom[0];
    case GRAFFITI_CUSTOM_LARGE:
        return &PORT.custom[1];
    case GRAFFITI_CUSTOM_XLARGE:
        return &PORT.custom[2];
    default:
        return 0;
    }
#endif
}

int read_graffiti_entry(int drive, int type, int index, void *buffer)
{
#ifdef NONMATCHING
    if (!READER || !buffer || graffiti_port_index(drive) < 0 ||
        READER->state != GRAFFITI_READER_POLL) {
        return 0;
    }
#endif
    if (buIsReady(drive)) {
        READER->drive = drive;
        READER->state = GRAFFITI_READER_LOAD;
        READER->done = 0;
        READER->file_type = type;
        READER->index = index;
        READER->output = buffer;
#ifdef NONMATCHING
        READER->size = 0;
#endif
        return 1;
    }
    return 0;
}

int select_graffiti_entry(int drive, int type, int index)
{
    GraffitiEntry *entry;
#ifdef NONMATCHING
    int slot = graffiti_port_index(drive);
    if (!READER || slot < 0 || slot >= GRAFFITI_PORTS) {
        return -1;
    }
#endif
    READER->file_type = type;
    switch (type) {
    case GRAFFITI_FILE_SMALL:
    case GRAFFITI_FILE_LARGE:
    case GRAFFITI_FILE_XLARGE:
    case GRAFFITI_CUSTOM_SMALL:
    case GRAFFITI_CUSTOM_LARGE:
    case GRAFFITI_CUSTOM_XLARGE:
    case GRAFFITI_FILE_DREAMKEY:
        entry = get_graffiti_entry(drive, type, index);
        if (entry) {
            return entry->info.blocks ? entry->info.blocks : -1;
        } else {
            return -1;
        }
    /* @bug each test assigns 1 to the flag instead of reading it. the flag
     * ends up set and -1 is never returned */
    case GRAFFITI_FILE_SYSTEM:
#ifdef NONMATCHING
        return (READER->ports[slot].system = 1) ? SYSTEM_BLOCKS : -1;
#else
        return (PORT_FIELD(signed char, system) = 1) ? SYSTEM_BLOCKS : -1;
#endif
    case GRAFFITI_FILE_VM:
#ifdef NONMATCHING
        return (READER->ports[slot].vm = 1) ? PROGRAM_BLOCKS : -1;
#else
        return (PORT_FIELD(signed char, vm) = 1) ? PROGRAM_BLOCKS : -1;
#endif
    }
    /* @bug the original returns no value for any other type */
#ifndef __MWERKS__
    return -1;
#endif
}
