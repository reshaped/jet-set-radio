#include "archives/buffers.h"
#include "stages/textures.h"
#include "archives/read_list.h"

/* areas 1 and 3 read STAGE2TXP_AREA1's members, as area 0 does: STAGE2TXP_AREA2
 * and STAGE2TXP_AREA4 have none. area 1's reads load under BATCH_AREA_1, area
 * 0's group. release_area_textures (task/attract_areas.c) releases area 1 by
 * its own, BATCH_AREA_2, which no read here loads under */
static ArchiveRead kogane_areas[][3] = {
    {
        STAGE_TEXTURES(STAGE2TXP_AREA1, 0, option_buffer,
                       stage2txp_area1_00_textures, BATCH_AREA_1),
        STAGE_TEXTURES(STAGE2TXP_AREA1, 1, option_buffer,
                       stage2txp_area1_01_textures, BATCH_AREA_1),
        END_LIST,
    },
    {
        STAGE_TEXTURES(STAGE2TXP_AREA1, 0, option_buffer,
                       stage2txp_area1_00_textures, BATCH_AREA_1),
        STAGE_TEXTURES(STAGE2TXP_AREA1, 1, option_buffer,
                       stage2txp_area1_01_textures, BATCH_AREA_1),
        END_LIST,
    },
    {
        STAGE_TEXTURES(STAGE2TXP_AREA3, 0, option_buffer,
                       stage2txp_area3_00_textures, BATCH_AREA_3),
        STAGE_TEXTURES(STAGE2TXP_AREA3, 1, option_buffer,
                       stage2txp_area3_01_textures, BATCH_AREA_3),
        END_LIST,
    },
    {
        STAGE_TEXTURES(STAGE2TXP_AREA1, 0, option_buffer,
                       stage2txp_area1_00_textures, BATCH_AREA_4),
        STAGE_TEXTURES(STAGE2TXP_AREA1, 1, option_buffer,
                       stage2txp_area1_01_textures, BATCH_AREA_4),
        END_LIST,
    },
};

ArchiveRead *stage2_area_loads[] = {
    kogane_areas[0],
    kogane_areas[1],
    kogane_areas[2],
    kogane_areas[3],
};
