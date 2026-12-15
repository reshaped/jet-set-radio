#ifndef JGR_STAGE_TEXTURES_H
#define JGR_STAGE_TEXTURES_H

#include "archives/requests.h"

/* the sets.h files list each texture set as SET(id, capacity, count, init).
 * here each becomes a field set_<id>. it holds the set's names, the
 * TextureList that points at them and an image pointer for each */
#define SET(id, capacity, count, init)                                         \
    struct {                                                                   \
        TextureName names[capacity];                                           \
        TextureList list;                                                      \
        void *images[capacity];                                                \
    } set_##id;

typedef struct {
#include "stages/shibuya/sets.h"
} Stage1Textures;

extern Stage1Textures stage1_textures;

typedef struct {
#include "stages/kogane/sets.h"
} Stage2Textures;

extern Stage2Textures stage2_textures;

#undef SET
/* Benten's sets have no image pointers */
#define SET(id, capacity, count, init)                                         \
    struct {                                                                   \
        TextureName names[capacity];                                           \
        TextureList list;                                                      \
    } set_##id;

typedef struct {
#include "stages/benten/sets.h"
} Stage3Textures;

/* stage3_set_718 is a list of its own, outside Stage3Textures */
extern Stage3Textures stage3_textures;
extern TextureList stage3_set_718;

#undef SET

/* each batch fills texture slots from the archive member its name gives.
 * stage1txp_area2_00_textures is for member 0 of STAGE1TXP_AREA2 */
extern TextureBatch stage1txp_all_00_textures[];
extern TextureBatch stage1txp_area2_00_textures[];
extern TextureBatch stage1txp_area2_01_textures[];
extern TextureBatch stage1txp_area3_00_textures[];
extern TextureBatch stage1txp_area3_01_textures[];
extern TextureBatch stage1txp_area4_00_textures[];
extern TextureBatch stage1txp_area4_01_textures[];
extern TextureBatch stage1txp_area4_02_textures[];
extern TextureBatch stage2txp_all_00_textures[];
extern TextureBatch stage2txp_area1_00_textures[];
extern TextureBatch stage2txp_area1_01_textures[];
extern TextureBatch stage2txp_area3_00_textures[];
extern TextureBatch stage2txp_area3_01_textures[];
extern TextureBatch stage3txp_all_00_textures[];
extern TextureBatch stage3txp_zone1_00_textures[];
extern TextureBatch stage3txp_zone1_01_textures[];
extern TextureBatch stage3txp_zone1_02_textures[];
extern TextureBatch stage3txp_zone1_03_textures[];
extern TextureBatch stage3txp_zone1_04_textures[];
extern TextureBatch stage3txp_zone2_00_textures[];
extern TextureBatch stage3txp_zone2_01_textures[];
extern TextureBatch stage3txp_zone2_02_textures[];
extern TextureBatch stage3txp_zone2_03_textures[];

#endif
