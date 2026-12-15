/* nothing reads unused_demo_reads, which is empty. its first entry is
 * an end marker: its partition is PARTITION_COUNT, whatever its other
 * fields hold */
#include "archives/buffers.h"
#include "archives/read_list.h"

ArchiveRead unused_demo_reads[] = {{PARTITION_COUNT, 1,
                                    READ_POINTER(stage_buffer), READ_POINTER(0),
                                    1, READ_TEXTURES, 0, 0},
                                   END_LIST};
