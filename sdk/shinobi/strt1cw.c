#include <sg_xpt.h>

/* three tables of 16 whose names say they hold the starts, ends and sizes of
 * sections called PSGSFD. every one is empty, at sdk_ram_end, and nothing
 * reads the tables */
extern Uint8 sdk_ram_end[];
#define EMPTY_GROUP sdk_ram_end, sdk_ram_end, sdk_ram_end, sdk_ram_end

Uint8 *const _START_PSGSFD[16] = {
    EMPTY_GROUP,
    EMPTY_GROUP,
    EMPTY_GROUP,
    EMPTY_GROUP,
};
Uint8 *const _END_PSGSFD[16] = {
    EMPTY_GROUP,
    EMPTY_GROUP,
    EMPTY_GROUP,
    EMPTY_GROUP,
};
const Uint32 _SIZE_PSGSFD[16] = {0};
