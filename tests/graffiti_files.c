#include <assert.h>
#include <string.h>
#include "graffiti/graffiti_reader.h"

/* every name comes from the card at backup_ports[3] */
#define BACKUP_PORT 3

static int files;

void set_graffiti_entry(GraffitiEntry *entry, char *name, int type, int index)
{
    assert(index == BACKUP_PORT);
    entry->type = type;
    strcpy(entry->filename, name);
    ++files;
}

int main(void)
{
    GraffitiPort port = {0};
    int i;
    /* the last three names match nothing. JETGRIND is shorter than every
     * prefix, and JETGRIND_ with 0xff differs from each in its tenth byte.
     * JETGRIND__VX differs from JETGRIND__VM only in its last byte */
    char *names[] = {"JETGRIND_SYS",  "JETGRIND__VM", "JETGRIND_NET",
                     "JETGRIND_SMA",  "JETGRIND_LAR", "JETGRIND_XLA",
                     "JETGRIND_S00",  "JETGRIND_S01", "JETGRIND_L09",
                     "JETGRIND_X04",  "DREAMKEY.P01", "JETGRIND",
                     "JETGRIND_\xff", "JETGRIND__VX"};

    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])); ++i) {
        classify_graffiti_file(0, &port, names[i], BACKUP_PORT);
    }
    assert(port.system && port.vm && port.network);
    assert(files == 8);
    for (i = 0; i < 3; ++i) {
        assert(port.custom_flags[i] &&
               port.custom[i].type == GRAFFITI_CUSTOM_SMALL + i);
        assert(!strcmp(port.custom[i].filename, names[3 + i]));
    }
    assert(port.small.count == 2 &&
           port.small.entries[0].type == GRAFFITI_FILE_SMALL);
    assert(!strcmp(port.small.entries[0].filename, "JETGRIND_S00"));
    assert(!strcmp(port.small.entries[1].filename, "JETGRIND_S01"));
    assert(port.large.count == 1 &&
           port.large.entries[0].type == GRAFFITI_FILE_LARGE);
    assert(port.xlarge.count == 1 &&
           port.xlarge.entries[0].type == GRAFFITI_FILE_XLARGE);
    assert(port.dreamkey.count == 1 &&
           port.dreamkey.entries[0].type == GRAFFITI_FILE_DREAMKEY);
    return 0;
}
