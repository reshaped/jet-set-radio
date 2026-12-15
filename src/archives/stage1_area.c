#include "archives/buffers.h"
#include "stages/textures.h"
#include "archives/read_list.h"

/* area 0 reads nothing, since STAGE1TXP_AREA1 has no members.
 * load_area_textures marks an empty row ready without reading
 * (task/attract_areas.c) */
static ArchiveRead shibuya_area1[] = {
    END_LIST,
};
static ArchiveRead shibuya_area2[] = {
    STAGE_TEXTURES(STAGE1TXP_AREA2, 0, option_buffer,
                   stage1txp_area2_00_textures, BATCH_AREA_2),
    STAGE_TEXTURES(STAGE1TXP_AREA2, 1, option_buffer,
                   stage1txp_area2_01_textures, BATCH_AREA_2),
    END_LIST,
};
static ArchiveRead shibuya_area3[] = {
    STAGE_TEXTURES(STAGE1TXP_AREA3, 0, option_buffer,
                   stage1txp_area3_00_textures, BATCH_AREA_3),
    STAGE_TEXTURES(STAGE1TXP_AREA3, 1, option_buffer,
                   stage1txp_area3_01_textures, BATCH_AREA_3),
    END_LIST,
};
static ArchiveRead shibuya_area4[] = {
    STAGE_TEXTURES(STAGE1TXP_AREA4, 0, option_buffer,
                   stage1txp_area4_00_textures, BATCH_AREA_4),
    STAGE_TEXTURES(STAGE1TXP_AREA4, 1, option_buffer,
                   stage1txp_area4_01_textures, BATCH_AREA_4),
    STAGE_TEXTURES(STAGE1TXP_AREA4, 2, option_buffer,
                   stage1txp_area4_02_textures, BATCH_AREA_4),
    END_LIST,
};

ArchiveRead *stage1_area_loads[] = {
    shibuya_area1,
    shibuya_area2,
    shibuya_area3,
    shibuya_area4,
};
