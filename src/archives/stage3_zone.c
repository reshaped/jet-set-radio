#include "stages/textures.h"
#include "archives/read_list.h"

static ArchiveRead benten_zone1[] = {
    STAGE_TEXTURES(STAGE3TXP_ZONE1, 0, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone1_00_textures, BATCH_AREA_1),
    STAGE_TEXTURES(STAGE3TXP_ZONE1, 1, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone1_01_textures, BATCH_AREA_1),
    STAGE_TEXTURES(STAGE3TXP_ZONE1, 2, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone1_02_textures, BATCH_AREA_1),
    STAGE_TEXTURES(STAGE3TXP_ZONE1, 3, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone1_03_textures, BATCH_AREA_1),
    STAGE_TEXTURES(STAGE3TXP_ZONE1, 4, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone1_04_textures, BATCH_AREA_1),
    END_LIST,
};
static ArchiveRead benten_zone2[] = {
    STAGE_TEXTURES(STAGE3TXP_ZONE2, 0, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone2_00_textures, BATCH_AREA_2),
    STAGE_TEXTURES(STAGE3TXP_ZONE2, 1, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone2_01_textures, BATCH_AREA_2),
    STAGE_TEXTURES(STAGE3TXP_ZONE2, 2, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone2_02_textures, BATCH_AREA_2),
    STAGE_TEXTURES(STAGE3TXP_ZONE2, 3, ZONE_TEXTURE_BUFFER,
                   stage3txp_zone2_03_textures, BATCH_AREA_2),
    END_LIST,
};

ArchiveRead *stage3_zone_loads[] = {
    benten_zone1,
    benten_zone2,
};
