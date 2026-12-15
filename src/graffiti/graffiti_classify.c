/* the custom designs' names are matched before the size prefixes. each custom
 * design's name begins with its size's prefix */
#include "graffiti/graffiti_reader.h"
#include "system/member_offset.h"
#include "save/compare_names.h"

#ifdef __MWERKS__
int strncmp(const char *a, const char *b, unsigned n);

/* n * sizeof(GraffitiEntry), spelled in shifts as the original's code
 * computes it */
#define ENTRY_OFFSET(n)                                                        \
    (offset = (unsigned)(n) << 2, offset += (n), offset << 3)
#define NEXT_ENTRY(list)                                                       \
    ((GraffitiEntry *)((char *)ENTRY_OFFSET(port->list.count) +                \
                       (unsigned)port +                                        \
                       MEMBER_OFFSET(GraffitiPort, list.entries)))
#else
#include <string.h>
#define NEXT_ENTRY(list) (&port->list.entries[port->list.count])
#endif

#ifdef NONMATCHING
#define ADD_ENTRY(list, type)                                                  \
    do {                                                                       \
        if (port->list.count >= 0 &&                                           \
            port->list.count < GRAFFITI_LIST_CAPACITY) {                       \
            set_graffiti_entry(NEXT_ENTRY(list), name, type, slot);            \
            port->list.count++;                                                \
        }                                                                      \
    } while (0)
#else
/* @bug a full list still takes the next file, written past its entries */
#define ADD_ENTRY(list, type)                                                  \
    do {                                                                       \
        set_graffiti_entry(NEXT_ENTRY(list), name, type, slot);                \
        port->list.count++;                                                    \
    } while (0)
#endif

/* the Japanese name table has a fourth name, JETRADIO_SYS, ahead of its own
 * system file's */
#ifdef JGR_JP
#define SYSTEM_OFFSET (4 * VMU_NAME_BYTES)
#else
#define SYSTEM_OFFSET (3 * VMU_NAME_BYTES)
#endif

/* four prefixes follow the system, VM and network names: DreamKey's, then
 * each size's */
#define FILE_PREFIX(n)                                                         \
    (backup_filenames + SYSTEM_OFFSET + 3 * VMU_NAME_BYTES +                   \
     (n) * VMU_PREFIX_BYTES)

void classify_graffiti_file(GraffitiReader *reader, GraffitiPort *port,
                            char *name, int slot)
{
#ifdef __MWERKS__
    unsigned offset;
#endif

#ifdef JGR_JP
    /* JETRADIO_SYS begins with the small prefix. this return keeps it out of
     * the small list */
    if (!compare_names(name, backup_filenames + 3 * VMU_NAME_BYTES)) {
        return;
    }
#endif
    if (!compare_names(name, backup_filenames + SYSTEM_OFFSET)) {
        port->system = 1;
    } else if (!compare_names(name, backup_filenames + SYSTEM_OFFSET +
                                        VMU_NAME_BYTES)) {
        port->vm = 1;
    } else if (!compare_names(name, backup_filenames + SYSTEM_OFFSET +
                                        2 * VMU_NAME_BYTES)) {
        port->network = 1;
    } else if (!strncmp(name, FILE_PREFIX(0), VMU_PREFIX_BYTES - 1)) {
        ADD_ENTRY(dreamkey, GRAFFITI_FILE_DREAMKEY);
    } else if (!compare_names(name, backup_filenames)) {
        set_graffiti_entry(&port->custom[0], name, GRAFFITI_CUSTOM_SMALL, slot);
        port->custom_flags[0] = 1;
    } else if (!compare_names(name, backup_filenames + VMU_NAME_BYTES)) {
        set_graffiti_entry(&port->custom[1], name, GRAFFITI_CUSTOM_LARGE, slot);
        port->custom_flags[1] = 1;
    } else if (!compare_names(name, backup_filenames + 2 * VMU_NAME_BYTES)) {
        set_graffiti_entry(&port->custom[2], name, GRAFFITI_CUSTOM_XLARGE,
                           slot);
        port->custom_flags[2] = 1;
    } else if (!strncmp(name, FILE_PREFIX(1), VMU_PREFIX_BYTES - 1)) {
        ADD_ENTRY(small, GRAFFITI_FILE_SMALL);
    } else if (!strncmp(name, FILE_PREFIX(2), VMU_PREFIX_BYTES - 1)) {
        ADD_ENTRY(large, GRAFFITI_FILE_LARGE);
    } else if (!strncmp(name, FILE_PREFIX(3), VMU_PREFIX_BYTES - 1)) {
        ADD_ENTRY(xlarge, GRAFFITI_FILE_XLARGE);
    }
}
