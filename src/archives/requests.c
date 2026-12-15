/* the read lists of requests.h's tables. most texture reads go to demo_buffer.
 * process_transition loads one read's textures before the next read overwrites
 * the buffer */
#include "archives/buffers.h"
#include "stages/textures.h"
#include "demos/sets.h"
#include "textures/archives.h"
#include "archives/read_list.h"
#include "event/demo_replay.h"
#include "sound/effect_banks.h"

static ArchiveRead logo_reads[][2] = {
    {TEXTURES(SEGALOGO, 3, demo_buffer, segalogo_03_textures, TEXTURE_MENU),
     END_LIST},
    {TEXTURES(SEGALOGO, 0, demo_buffer, segalogo_00_textures, TEXTURE_MENU),
     END_LIST},
};

ArchiveRead *logo_loads[] = {logo_reads[0], logo_reads[1], 0};

static ArchiveRead title_reads[][4] = {
    {
        TEXTURES(TITLE, 1, demo_buffer, title_01_textures, TEXTURE_TITLE),
        TEXTURES(SEGALOGO, 2, demo_buffer, segalogo_02_textures, TEXTURE_SCENE),
        DATA(TITLE, 0, option_buffer),
        END_LIST,
    },
};

ArchiveRead *title_loads[] = {title_reads[0], 0};

static ArchiveRead title_logo_reads[][2] = {
    {TEXTURES(SEGALOGO, 1, demo_buffer, segalogo_01_textures, TEXTURE_SCENE),
     END_LIST},
};

ArchiveRead *title_logo_loads[] = {
    title_logo_reads[0],
};

static ArchiveRead garage_reads[][6] = {
    {
        TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0,
                 TEXTURE_MENU_SHARED),
        TEXTURES(FONTBASIC, 0, demo_buffer, font_textures_1,
                 TEXTURE_MENU_SHARED),
        TEXTURES(GARAGE, 0, demo_buffer, garage_00_textures, TEXTURE_MENU),
        TEXTURES(GARAGE, 2, demo_buffer, garage_02_textures, TEXTURE_MENU),
        DATA(GARAGE, 1, demo_buffer),
        END_LIST,
    },
};

ArchiveRead *garage_loads[] = {
    garage_reads[0],
};

static ArchiveRead mark_editor_reads[][6] = {
    {
        TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
        TEXTURES(FONTBASIC, 0, demo_buffer, font_textures_1, TEXTURE_SCENE),
        TEXTURES(FONTSIMPLE, 0, demo_buffer, font_textures_2, TEXTURE_SCENE),
        TEXTURES(MARKEDIT, 0, demo_buffer, markedit_00_textures, TEXTURE_SCENE),
        DATA(MARKEDIT, 1, markedit_buffer),
        END_LIST,
    },
};

ArchiveRead *mark_editor_loads[] = {
    mark_editor_reads[0],
};

/* the PLAYER.AFS pairs of SKATER_BEAT to SKATER_GARAM, in enum SkaterId's
 * order (player/skater.h). RIVALS holds the six from SKATER_POISON_JAM, with
 * SKATER_POISON_JAM_ALT fourth. player_loads and rival_loads move
 * SKATER_POISON_JAM_ALT's pair after SKATER_POTS' */
#define SKATERS(slot, group)                                                   \
    PLAYER_PAIR(8, slot, group), PLAYER_PAIR(12, slot, group),                 \
        PLAYER_PAIR(6, slot, group), PLAYER_PAIR(4, slot, group),              \
        PLAYER_PAIR(2, slot, group), PLAYER_PAIR(14, slot, group),             \
        PLAYER_PAIR(22, slot, group), PLAYER_PAIR(0, slot, group),             \
        PLAYER_PAIR(32, slot, group), PLAYER_PAIR(18, slot, group)
#define RIVALS(slot, group)                                                    \
    PLAYER_PAIR(28, slot, group), PLAYER_PAIR(24, slot, group),                \
        PLAYER_PAIR(26, slot, group), PLAYER_PAIR(30, slot, group),            \
        PLAYER_PAIR(10, slot, group), PLAYER_PAIR(20, slot, group)

static ArchiveRead player_reads[][3] = {
    SKATERS(PLAYER_SLOT_0, TEXTURE_PLAYER),
    RIVALS(PLAYER_SLOT_0, TEXTURE_PLAYER),
};

ArchiveRead *player_loads[] = {
    player_reads[0],  player_reads[1],  player_reads[2],  player_reads[3],
    player_reads[4],  player_reads[5],  player_reads[6],  player_reads[7],
    player_reads[8],  player_reads[9],  player_reads[10], player_reads[11],
    player_reads[12], player_reads[14], player_reads[15], player_reads[13],
    player_reads[0],
};

static ArchiveRead effects_reads[][3] = {
    {
        ARCHIVE_MEMBER(PLAYER, 17, PLAYER_EFFECT_TEXTURES, 0, TEXTURE_SCENE,
                       READ_EFFECT_TEXTURES, 0, 0),
        DATA(PLAYER, 16, player_effect_buffer),
        END_LIST,
    },
};

ArchiveRead *effects_loads[] = {
    effects_reads[0],
};

static ArchiveRead rival_reads[][3] = {
    RIVALS(PLAYER_SLOT_1, TEXTURE_RIVAL),
};

ArchiveRead *rival_loads[] = {
    rival_reads[0], rival_reads[1], rival_reads[2],
    rival_reads[4], rival_reads[5], rival_reads[3],
};

static ArchiveRead second_player_reads[][3] = {
    SKATERS(PLAYER_SLOT_1, TEXTURE_RIVAL),
};

ArchiveRead *second_player_loads[] = {
    second_player_reads[0], second_player_reads[1], second_player_reads[2],
    second_player_reads[3], second_player_reads[4], second_player_reads[5],
    second_player_reads[6], second_player_reads[7], second_player_reads[8],
    second_player_reads[9],
};

static ArchiveRead player_slot0_reads[][3] = {
    SKATERS(PLAYER_SLOT_0, TEXTURE_SCENE),
};

ArchiveRead *player_slot0_loads[] = {
    player_slot0_reads[0], player_slot0_reads[1], player_slot0_reads[2],
    player_slot0_reads[3], player_slot0_reads[4], player_slot0_reads[5],
    player_slot0_reads[6], player_slot0_reads[7], player_slot0_reads[8],
    player_slot0_reads[9],
};

static ArchiveRead player_slot1_reads[][3] = {
    SKATERS(PLAYER_SLOT_1, TEXTURE_SCENE),
};

ArchiveRead *player_slot1_loads[] = {
    player_slot1_reads[0], player_slot1_reads[1], player_slot1_reads[2],
    player_slot1_reads[3], player_slot1_reads[4], player_slot1_reads[5],
    player_slot1_reads[6], player_slot1_reads[7], player_slot1_reads[8],
    player_slot1_reads[9],
};

static ArchiveRead player_slot2_reads[][3] = {
    SKATERS(PLAYER_SLOT_2, TEXTURE_SCENE),
};

ArchiveRead *player_slot2_loads[] = {
    player_slot2_reads[0], player_slot2_reads[1], player_slot2_reads[2],
    player_slot2_reads[3], player_slot2_reads[4], player_slot2_reads[5],
    player_slot2_reads[6], player_slot2_reads[7], player_slot2_reads[8],
    player_slot2_reads[9],
};

static ArchiveRead player_slot3_reads[][3] = {
    SKATERS(PLAYER_SLOT_3, TEXTURE_SCENE),
};

ArchiveRead *player_slot3_loads[] = {
    player_slot3_reads[0], player_slot3_reads[1], player_slot3_reads[2],
    player_slot3_reads[3], player_slot3_reads[4], player_slot3_reads[5],
    player_slot3_reads[6], player_slot3_reads[7], player_slot3_reads[8],
    player_slot3_reads[9],
};

#undef SKATERS
#undef RIVALS

/* a row with textures reads its data members after them. the textures of each
 * group up to STAGE_GRIND_SQUARE reach past game_buffer, which lies 0x180000
 * into demo_buffer */
static ArchiveRead shibuya_reads[] = {
    STAGE_TEXTURES(STAGE1TXP_ALL, 0, demo_buffer, stage1txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 46, demo_buffer, crowd_a_textures, TEXTURE_SCENE),
    DATA(STAGE1, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 47, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead kogane_reads[] = {
    STAGE_TEXTURES(STAGE2TXP_ALL, 0, demo_buffer, stage2txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 48, demo_buffer, crowd_b_textures, TEXTURE_SCENE),
    DATA(STAGE2, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 49, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead benten_reads[] = {
    STAGE_TEXTURES(STAGE3TXP_ALL, 0, demo_buffer, stage3txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 50, demo_buffer, crowd_c_textures, TEXTURE_SCENE),
    DATA(STAGE3, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 51, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead final_stage_reads[] = {
    TEXTURES(STAGELAST, 0, demo_buffer, stagelast_00_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    DATA(STAGELAST, 1, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    END_LIST,
};
static ArchiveRead bantam_reads[] = {
    TEXTURES(STAGE5, 1, demo_buffer, stage5_01_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 52, demo_buffer, crowd_e_textures, TEXTURE_SCENE),
    DATA(STAGE5, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead grind_square_reads[] = {
    TEXTURES(STAGE6, 1, demo_buffer, stage6_01_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 52, demo_buffer, crowd_e_textures, TEXTURE_SCENE),
    DATA(STAGE6, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead extra_stage_reads[] = {
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    DATA(STAGECHK, 0, stage_buffer),
    DATA(GAME, 0, game_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    END_LIST,
};
static ArchiveRead shibuya_layout[] = {
    DATA(STAGE1, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 47, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead shibuya_graphics[] = {
    STAGE_TEXTURES(STAGE1TXP_ALL, 0, demo_buffer, stage1txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 46, demo_buffer, crowd_a_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    END_LIST,
};
static ArchiveRead kogane_layout[] = {
    DATA(STAGE2, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 49, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead kogane_graphics[] = {
    STAGE_TEXTURES(STAGE2TXP_ALL, 0, demo_buffer, stage2txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 48, demo_buffer, crowd_b_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    END_LIST,
};
static ArchiveRead benten_layout[] = {
    DATA(STAGE3, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 51, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead benten_graphics[] = {
    STAGE_TEXTURES(STAGE3TXP_ALL, 0, demo_buffer, stage3txp_all_00_textures,
                   BATCH_STAGE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 50, demo_buffer, crowd_c_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    END_LIST,
};
static ArchiveRead final_stage_layout[] = {
    DATA(STAGELAST, 1, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    END_LIST,
};
static ArchiveRead final_stage_graphics[] = {
    TEXTURES(STAGELAST, 0, demo_buffer, stagelast_00_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    END_LIST,
};
/* STAGE5's and STAGE6's textures reach past STAGE_ENEMY_BUFFER, which lies
 * 0x2d0000 into demo_buffer. their graphics rows read the data members again
 * after them */
static ArchiveRead bantam_layout[] = {
    DATA(STAGE5, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead bantam_graphics[] = {
    TEXTURES(STAGE5, 1, demo_buffer, stage5_01_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 52, demo_buffer, crowd_e_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    DATA(STAGE5, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead grind_square_layout[] = {
    DATA(STAGE6, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};
static ArchiveRead grind_square_graphics[] = {
    TEXTURES(STAGE6, 1, demo_buffer, stage6_01_textures, TEXTURE_SCENE),
    TEXTURES(GAME, 1, demo_buffer, game_01_textures, TEXTURE_SCENE),
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(ENEMY, 44, demo_buffer, enemy_fx_textures, TEXTURE_SCENE),
    TEXTURES(ENEMY, 52, demo_buffer, crowd_e_textures, TEXTURE_SCENE),
    DATA(GAME, 0, game_buffer),
    DATA(STAGE6, 0, stage_buffer),
    DATA(ENEMY, 45, enemy_shared_buffer),
    DATA(ENEMY, 53, STAGE_ENEMY_BUFFER),
    END_LIST,
};

ArchiveRead *stage_loads[] = {
    shibuya_reads,         kogane_reads,       benten_reads,
    final_stage_reads,     bantam_reads,       grind_square_reads,
    extra_stage_reads,     shibuya_layout,     shibuya_graphics,
    kogane_layout,         kogane_graphics,    benten_layout,
    benten_graphics,       final_stage_layout, final_stage_graphics,
    bantam_layout,         bantam_graphics,    grind_square_layout,
    grind_square_graphics,
};

/* a MISSIONDATA member is a linked list of StageRecords (task/stage_record.c),
 * and a MISSIONSET member one of MissionSets (object/mission_set.h) */
#define MISSION_DATA(n) {DATA(MISSIONDATA, n, MISSION_DATA_BUFFER), END_LIST}

static ArchiveRead mission_data_reads[][2] = {
    MISSION_DATA(0),  MISSION_DATA(1),  MISSION_DATA(2),  MISSION_DATA(3),
    MISSION_DATA(4),  MISSION_DATA(5),  MISSION_DATA(6),  MISSION_DATA(7),
    MISSION_DATA(8),  MISSION_DATA(9),  MISSION_DATA(10), MISSION_DATA(11),
    MISSION_DATA(12), MISSION_DATA(13), MISSION_DATA(14), MISSION_DATA(15),
    MISSION_DATA(16), MISSION_DATA(17), MISSION_DATA(18), MISSION_DATA(19),
    MISSION_DATA(20), MISSION_DATA(21), MISSION_DATA(22), MISSION_DATA(23),
    MISSION_DATA(24), MISSION_DATA(25), MISSION_DATA(26), MISSION_DATA(27),
    MISSION_DATA(28), MISSION_DATA(29), MISSION_DATA(30), MISSION_DATA(31),
    MISSION_DATA(32), MISSION_DATA(33), MISSION_DATA(34), MISSION_DATA(35),
    MISSION_DATA(36), MISSION_DATA(37), MISSION_DATA(38), MISSION_DATA(39),
    MISSION_DATA(40), MISSION_DATA(41), MISSION_DATA(42), MISSION_DATA(43),
    MISSION_DATA(44), MISSION_DATA(45), MISSION_DATA(46), MISSION_DATA(47),
    MISSION_DATA(48), MISSION_DATA(49), MISSION_DATA(50), MISSION_DATA(51),
    MISSION_DATA(52)};

#undef MISSION_DATA

ArchiveRead *mission_data_loads[] = {
    mission_data_reads[0],  mission_data_reads[1],  mission_data_reads[2],
    mission_data_reads[3],  mission_data_reads[4],  mission_data_reads[5],
    mission_data_reads[6],  mission_data_reads[7],  mission_data_reads[8],
    mission_data_reads[9],  mission_data_reads[10], mission_data_reads[11],
    mission_data_reads[12], mission_data_reads[13], mission_data_reads[14],
    mission_data_reads[15], mission_data_reads[16], mission_data_reads[17],
    mission_data_reads[18], mission_data_reads[19], mission_data_reads[20],
    mission_data_reads[21], mission_data_reads[22], mission_data_reads[23],
    mission_data_reads[24], mission_data_reads[25], mission_data_reads[26],
    mission_data_reads[27], mission_data_reads[28], mission_data_reads[29],
    mission_data_reads[30], mission_data_reads[31], mission_data_reads[32],
    mission_data_reads[33], mission_data_reads[34], mission_data_reads[35],
    mission_data_reads[36], mission_data_reads[37], mission_data_reads[38],
    mission_data_reads[39], mission_data_reads[40], mission_data_reads[41],
    mission_data_reads[42], mission_data_reads[43], mission_data_reads[44],
    mission_data_reads[45], mission_data_reads[46], mission_data_reads[47],
    mission_data_reads[48], mission_data_reads[49], mission_data_reads[50],
    mission_data_reads[51], mission_data_reads[52],
};

#define MISSION_SET(n) {DATA(MISSIONSET, n, MISSION_SET_BUFFER), END_LIST}

static ArchiveRead mission_set_reads[][2] = {
    MISSION_SET(0),  MISSION_SET(1),  MISSION_SET(2),  MISSION_SET(3),
    MISSION_SET(4),  MISSION_SET(5),  MISSION_SET(6),  MISSION_SET(7),
    MISSION_SET(8),  MISSION_SET(9),  MISSION_SET(10), MISSION_SET(11),
    MISSION_SET(12), MISSION_SET(13), MISSION_SET(14), MISSION_SET(15),
    MISSION_SET(16), MISSION_SET(17), MISSION_SET(18), MISSION_SET(19),
    MISSION_SET(20), MISSION_SET(21), MISSION_SET(22), MISSION_SET(23),
    MISSION_SET(24), MISSION_SET(25), MISSION_SET(26), MISSION_SET(27),
    MISSION_SET(28), MISSION_SET(29), MISSION_SET(30), MISSION_SET(31),
    MISSION_SET(32), MISSION_SET(33), MISSION_SET(34), MISSION_SET(35),
    MISSION_SET(36), MISSION_SET(37), MISSION_SET(38), MISSION_SET(39),
    MISSION_SET(40), MISSION_SET(41), MISSION_SET(42), MISSION_SET(43),
    MISSION_SET(44), MISSION_SET(45), MISSION_SET(46), MISSION_SET(47),
    MISSION_SET(48), MISSION_SET(49), MISSION_SET(50), MISSION_SET(51),
    MISSION_SET(52), MISSION_SET(53), MISSION_SET(54), MISSION_SET(55),
    MISSION_SET(56), MISSION_SET(57), MISSION_SET(58), MISSION_SET(59),
    MISSION_SET(60), MISSION_SET(61), MISSION_SET(62), MISSION_SET(63)};

#undef MISSION_SET

ArchiveRead *mission_set_loads[] = {
    mission_set_reads[0],  mission_set_reads[1],  mission_set_reads[2],
    mission_set_reads[3],  mission_set_reads[4],  mission_set_reads[5],
    mission_set_reads[6],  mission_set_reads[7],  mission_set_reads[8],
    mission_set_reads[9],  mission_set_reads[10], mission_set_reads[11],
    mission_set_reads[12], mission_set_reads[13], mission_set_reads[14],
    mission_set_reads[15], mission_set_reads[16], mission_set_reads[17],
    mission_set_reads[18], mission_set_reads[19], mission_set_reads[20],
    mission_set_reads[21], mission_set_reads[22], mission_set_reads[23],
    mission_set_reads[24], mission_set_reads[25], mission_set_reads[26],
    mission_set_reads[27], mission_set_reads[28], mission_set_reads[29],
    mission_set_reads[30], mission_set_reads[31], mission_set_reads[32],
    mission_set_reads[33], mission_set_reads[34], mission_set_reads[35],
    mission_set_reads[36], mission_set_reads[37], mission_set_reads[38],
    mission_set_reads[39], mission_set_reads[40], mission_set_reads[41],
    mission_set_reads[42], mission_set_reads[43], mission_set_reads[44],
    mission_set_reads[45], mission_set_reads[46], mission_set_reads[47],
    mission_set_reads[48], mission_set_reads[49], mission_set_reads[50],
    mission_set_reads[51], mission_set_reads[52], mission_set_reads[53],
    mission_set_reads[54], mission_set_reads[55], mission_set_reads[56],
    mission_set_reads[57], mission_set_reads[58], mission_set_reads[59],
    mission_set_reads[60], mission_set_reads[61], mission_set_reads[62],
    mission_set_reads[63],
};

#define DEMO_SCENE(id)                                                         \
    {TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),       \
     TEXTURES(DEMO##id, 1, demo_buffer, demo_##id##_textures, TEXTURE_SCENE),  \
     DATA(DEMO##id, 0, demo_buffer), END_LIST}

static ArchiveRead demo_reads[][4] = {
    DEMO_SCENE(01), DEMO_SCENE(02), DEMO_SCENE(03), DEMO_SCENE(04),
    DEMO_SCENE(05), DEMO_SCENE(06), DEMO_SCENE(07), DEMO_SCENE(08),
    DEMO_SCENE(09), DEMO_SCENE(10), DEMO_SCENE(11), DEMO_SCENE(12),
    DEMO_SCENE(13), DEMO_SCENE(14), DEMO_SCENE(15), DEMO_SCENE(16),
    DEMO_SCENE(17), DEMO_SCENE(18), DEMO_SCENE(19), DEMO_SCENE(20),
    DEMO_SCENE(21), DEMO_SCENE(22), DEMO_SCENE(23), DEMO_SCENE(24),
    DEMO_SCENE(25), DEMO_SCENE(26), DEMO_SCENE(27), DEMO_SCENE(28),
    DEMO_SCENE(29), DEMO_SCENE(30), DEMO_SCENE(31), DEMO_SCENE(32),
    DEMO_SCENE(33), DEMO_SCENE(34), DEMO_SCENE(35)};

#undef DEMO_SCENE

ArchiveRead *demo_loads[] = {
    demo_reads[0],  demo_reads[1],  demo_reads[2],  demo_reads[3],
    demo_reads[4],  demo_reads[5],  demo_reads[6],  demo_reads[7],
    demo_reads[8],  demo_reads[9],  demo_reads[10], demo_reads[11],
    demo_reads[12], demo_reads[13], demo_reads[14], demo_reads[15],
    demo_reads[16], demo_reads[17], demo_reads[18], demo_reads[19],
    demo_reads[20], demo_reads[21], demo_reads[22], demo_reads[23],
    demo_reads[24], demo_reads[25], demo_reads[26], demo_reads[27],
    demo_reads[28], demo_reads[29], demo_reads[30], demo_reads[31],
    demo_reads[32], demo_reads[33], demo_reads[34],
};

#define EVENT_DATA(n) {DATA(EVENT, n, event_buffer), END_LIST}

static ArchiveRead event_reads[][2] = {
    EVENT_DATA(0),   EVENT_DATA(2),   EVENT_DATA(4),   EVENT_DATA(6),
    EVENT_DATA(8),   EVENT_DATA(10),  EVENT_DATA(12),  EVENT_DATA(14),
    EVENT_DATA(16),  EVENT_DATA(18),  EVENT_DATA(20),  EVENT_DATA(22),
    EVENT_DATA(24),  EVENT_DATA(26),  EVENT_DATA(28),  EVENT_DATA(30),
    EVENT_DATA(32),  EVENT_DATA(34),  EVENT_DATA(36),  EVENT_DATA(38),
    EVENT_DATA(40),  EVENT_DATA(42),  EVENT_DATA(44),  EVENT_DATA(46),
    EVENT_DATA(48),  EVENT_DATA(50),  EVENT_DATA(52),  EVENT_DATA(54),
    EVENT_DATA(56),  EVENT_DATA(58),  EVENT_DATA(60),  EVENT_DATA(62),
    EVENT_DATA(64),  EVENT_DATA(66),  EVENT_DATA(68),  EVENT_DATA(70),
    EVENT_DATA(72),  EVENT_DATA(74),  EVENT_DATA(76),  EVENT_DATA(78),
    EVENT_DATA(80),  EVENT_DATA(82),  EVENT_DATA(84),  EVENT_DATA(86),
    EVENT_DATA(88),  EVENT_DATA(90),  EVENT_DATA(92),  EVENT_DATA(94),
    EVENT_DATA(96),  EVENT_DATA(98),  EVENT_DATA(100), EVENT_DATA(102),
    EVENT_DATA(104), EVENT_DATA(106), EVENT_DATA(108), EVENT_DATA(110),
    EVENT_DATA(112), EVENT_DATA(114), EVENT_DATA(116), EVENT_DATA(118),
    EVENT_DATA(120), EVENT_DATA(122), EVENT_DATA(124), EVENT_DATA(126),
    EVENT_DATA(128), EVENT_DATA(130), EVENT_DATA(132), EVENT_DATA(134),
    EVENT_DATA(136), EVENT_DATA(138), EVENT_DATA(140), EVENT_DATA(142),
    EVENT_DATA(144), EVENT_DATA(146), EVENT_DATA(148), EVENT_DATA(150),
    EVENT_DATA(152), EVENT_DATA(154), EVENT_DATA(156), EVENT_DATA(158),
    EVENT_DATA(160), EVENT_DATA(162), EVENT_DATA(164), EVENT_DATA(166),
    EVENT_DATA(168), EVENT_DATA(170), EVENT_DATA(172)};

#undef EVENT_DATA

ArchiveRead *event_loads[] = {
    event_reads[0],  event_reads[1],  event_reads[2],  event_reads[3],
    event_reads[4],  event_reads[5],  event_reads[6],  event_reads[7],
    event_reads[8],  event_reads[9],  event_reads[10], event_reads[11],
    event_reads[12], event_reads[13], event_reads[14], event_reads[15],
    event_reads[16], event_reads[17], event_reads[18], event_reads[19],
    event_reads[20], event_reads[21], event_reads[22], event_reads[23],
    event_reads[24], event_reads[25], event_reads[26], event_reads[27],
    event_reads[28], event_reads[29], event_reads[30], event_reads[31],
    event_reads[32], event_reads[33], event_reads[34], event_reads[35],
    event_reads[36], event_reads[37], event_reads[38], event_reads[39],
    event_reads[40], event_reads[41], event_reads[42], event_reads[43],
    event_reads[44], event_reads[45], event_reads[46], event_reads[47],
    event_reads[48], event_reads[49], event_reads[50], event_reads[51],
    event_reads[52], event_reads[53], event_reads[54], event_reads[55],
    event_reads[56], event_reads[57], event_reads[58], event_reads[59],
    event_reads[60], event_reads[61], event_reads[62], event_reads[63],
    event_reads[64], event_reads[65], event_reads[66], event_reads[67],
    event_reads[68], event_reads[69], event_reads[70], event_reads[71],
    event_reads[72], event_reads[73], event_reads[74], event_reads[75],
    event_reads[76], event_reads[77], event_reads[78], event_reads[79],
    event_reads[80], event_reads[81], event_reads[82], event_reads[83],
    event_reads[84], event_reads[85], event_reads[86],
};

static ArchiveRead replay_reads[][2] = {
    {DATA(PLAYDEMO, 0, REPLAY_BUFFER), END_LIST},
    {DATA(PLAYDEMO, 1, REPLAY_BUFFER), END_LIST},
    {DATA(PLAYDEMO, 2, REPLAY_BUFFER), END_LIST},
    {DATA(PLAYDEMO, 3, REPLAY_BUFFER), END_LIST},
    {DATA(PLAYDEMO, 4, REPLAY_BUFFER), END_LIST},
#ifdef JGR_JP
    {DATA(PLAYDEMO, 5, REPLAY_BUFFER), END_LIST},
#endif
};

ArchiveRead *replay_loads[] = {
    replay_reads[0], replay_reads[1], replay_reads[2],
    replay_reads[3], replay_reads[4],
#ifdef JGR_JP
    replay_reads[5],
#endif
};

#define LETTER_TEXTURE(n)                                                      \
    {TEXTURES(FONT3DTEX, n, demo_buffer, letter_textures[n].bindings,          \
              TEXTURE_FONT3D),                                                 \
     END_LIST}

static ArchiveRead font_texture_reads[][2] = {
    LETTER_TEXTURE(0),   LETTER_TEXTURE(1),   LETTER_TEXTURE(2),
    LETTER_TEXTURE(3),   LETTER_TEXTURE(4),   LETTER_TEXTURE(5),
    LETTER_TEXTURE(6),   LETTER_TEXTURE(7),   LETTER_TEXTURE(8),
    LETTER_TEXTURE(9),   LETTER_TEXTURE(10),  LETTER_TEXTURE(11),
    LETTER_TEXTURE(12),  LETTER_TEXTURE(13),  LETTER_TEXTURE(14),
    LETTER_TEXTURE(15),  LETTER_TEXTURE(16),  LETTER_TEXTURE(17),
    LETTER_TEXTURE(18),  LETTER_TEXTURE(19),  LETTER_TEXTURE(20),
    LETTER_TEXTURE(21),  LETTER_TEXTURE(22),  LETTER_TEXTURE(23),
    LETTER_TEXTURE(24),  LETTER_TEXTURE(25),  LETTER_TEXTURE(26),
    LETTER_TEXTURE(27),  LETTER_TEXTURE(28),  LETTER_TEXTURE(29),
    LETTER_TEXTURE(30),  LETTER_TEXTURE(31),  LETTER_TEXTURE(32),
    LETTER_TEXTURE(33),  LETTER_TEXTURE(34),  LETTER_TEXTURE(35),
    LETTER_TEXTURE(36),  LETTER_TEXTURE(37),  LETTER_TEXTURE(38),
    LETTER_TEXTURE(39),  LETTER_TEXTURE(40),  LETTER_TEXTURE(41),
    LETTER_TEXTURE(42),  LETTER_TEXTURE(43),  LETTER_TEXTURE(44),
    LETTER_TEXTURE(45),  LETTER_TEXTURE(46),  LETTER_TEXTURE(47),
    LETTER_TEXTURE(48),  LETTER_TEXTURE(49),  LETTER_TEXTURE(50),
    LETTER_TEXTURE(51),  LETTER_TEXTURE(52),  LETTER_TEXTURE(53),
    LETTER_TEXTURE(54),  LETTER_TEXTURE(55),  LETTER_TEXTURE(56),
    LETTER_TEXTURE(57),  LETTER_TEXTURE(58),  LETTER_TEXTURE(59),
    LETTER_TEXTURE(60),  LETTER_TEXTURE(61),  LETTER_TEXTURE(62),
    LETTER_TEXTURE(63),  LETTER_TEXTURE(64),  LETTER_TEXTURE(65),
    LETTER_TEXTURE(66),  LETTER_TEXTURE(67),  LETTER_TEXTURE(68),
    LETTER_TEXTURE(69),  LETTER_TEXTURE(70),  LETTER_TEXTURE(71),
    LETTER_TEXTURE(72),  LETTER_TEXTURE(73),  LETTER_TEXTURE(74),
    LETTER_TEXTURE(75),  LETTER_TEXTURE(76),  LETTER_TEXTURE(77),
    LETTER_TEXTURE(78),  LETTER_TEXTURE(79),  LETTER_TEXTURE(80),
    LETTER_TEXTURE(81),  LETTER_TEXTURE(82),  LETTER_TEXTURE(83),
    LETTER_TEXTURE(84),  LETTER_TEXTURE(85),  LETTER_TEXTURE(86),
    LETTER_TEXTURE(87),  LETTER_TEXTURE(88),  LETTER_TEXTURE(89),
    LETTER_TEXTURE(90),  LETTER_TEXTURE(91),  LETTER_TEXTURE(92),
    LETTER_TEXTURE(93),  LETTER_TEXTURE(94),  LETTER_TEXTURE(95),
    LETTER_TEXTURE(96),  LETTER_TEXTURE(97),  LETTER_TEXTURE(98),
    LETTER_TEXTURE(99),  LETTER_TEXTURE(100), LETTER_TEXTURE(101),
    LETTER_TEXTURE(102), LETTER_TEXTURE(103), LETTER_TEXTURE(104),
    LETTER_TEXTURE(105), LETTER_TEXTURE(106), LETTER_TEXTURE(107),
    LETTER_TEXTURE(108), LETTER_TEXTURE(109), LETTER_TEXTURE(110),
    LETTER_TEXTURE(111), LETTER_TEXTURE(112), LETTER_TEXTURE(113),
    LETTER_TEXTURE(114), LETTER_TEXTURE(115), LETTER_TEXTURE(116),
    LETTER_TEXTURE(117), LETTER_TEXTURE(118), LETTER_TEXTURE(119),
    LETTER_TEXTURE(120), LETTER_TEXTURE(121), LETTER_TEXTURE(122),
    LETTER_TEXTURE(123), LETTER_TEXTURE(124), LETTER_TEXTURE(125),
    LETTER_TEXTURE(126), LETTER_TEXTURE(127)};

#undef LETTER_TEXTURE

ArchiveRead *font_texture_loads[] = {
    font_texture_reads[0],   font_texture_reads[1],   font_texture_reads[2],
    font_texture_reads[3],   font_texture_reads[4],   font_texture_reads[5],
    font_texture_reads[6],   font_texture_reads[7],   font_texture_reads[8],
    font_texture_reads[9],   font_texture_reads[10],  font_texture_reads[11],
    font_texture_reads[12],  font_texture_reads[13],  font_texture_reads[14],
    font_texture_reads[15],  font_texture_reads[16],  font_texture_reads[17],
    font_texture_reads[18],  font_texture_reads[19],  font_texture_reads[20],
    font_texture_reads[21],  font_texture_reads[22],  font_texture_reads[23],
    font_texture_reads[24],  font_texture_reads[25],  font_texture_reads[26],
    font_texture_reads[27],  font_texture_reads[28],  font_texture_reads[29],
    font_texture_reads[30],  font_texture_reads[31],  font_texture_reads[32],
    font_texture_reads[33],  font_texture_reads[34],  font_texture_reads[35],
    font_texture_reads[36],  font_texture_reads[37],  font_texture_reads[38],
    font_texture_reads[39],  font_texture_reads[40],  font_texture_reads[41],
    font_texture_reads[42],  font_texture_reads[43],  font_texture_reads[44],
    font_texture_reads[45],  font_texture_reads[46],  font_texture_reads[47],
    font_texture_reads[48],  font_texture_reads[49],  font_texture_reads[50],
    font_texture_reads[51],  font_texture_reads[52],  font_texture_reads[53],
    font_texture_reads[54],  font_texture_reads[55],  font_texture_reads[56],
    font_texture_reads[57],  font_texture_reads[58],  font_texture_reads[59],
    font_texture_reads[60],  font_texture_reads[61],  font_texture_reads[62],
    font_texture_reads[63],  font_texture_reads[64],  font_texture_reads[65],
    font_texture_reads[66],  font_texture_reads[67],  font_texture_reads[68],
    font_texture_reads[69],  font_texture_reads[70],  font_texture_reads[71],
    font_texture_reads[72],  font_texture_reads[73],  font_texture_reads[74],
    font_texture_reads[75],  font_texture_reads[76],  font_texture_reads[77],
    font_texture_reads[78],  font_texture_reads[79],  font_texture_reads[80],
    font_texture_reads[81],  font_texture_reads[82],  font_texture_reads[83],
    font_texture_reads[84],  font_texture_reads[85],  font_texture_reads[86],
    font_texture_reads[87],  font_texture_reads[88],  font_texture_reads[89],
    font_texture_reads[90],  font_texture_reads[91],  font_texture_reads[92],
    font_texture_reads[93],  font_texture_reads[94],  font_texture_reads[95],
    font_texture_reads[96],  font_texture_reads[97],  font_texture_reads[98],
    font_texture_reads[99],  font_texture_reads[100], font_texture_reads[101],
    font_texture_reads[102], font_texture_reads[103], font_texture_reads[104],
    font_texture_reads[105], font_texture_reads[106], font_texture_reads[107],
    font_texture_reads[108], font_texture_reads[109], font_texture_reads[110],
    font_texture_reads[111], font_texture_reads[112], font_texture_reads[113],
    font_texture_reads[114], font_texture_reads[115], font_texture_reads[116],
    font_texture_reads[117], font_texture_reads[118], font_texture_reads[119],
    font_texture_reads[120], font_texture_reads[121], font_texture_reads[122],
    font_texture_reads[123], font_texture_reads[124], font_texture_reads[125],
    font_texture_reads[126], font_texture_reads[127],
};

/* a GLYPH's member is numbered as in the US FONT3DE.AFS. the European and
 * De La files have one more member, at ADDED_GLYPH_MEMBER. FONT_MEMBER
 * numbers the members from there on one higher */
#if defined(JGR_EU) || defined(JGR_JP)
#define ADDED_GLYPH_MEMBER 34
#define FONT_MEMBER(n) ((n) < ADDED_GLYPH_MEMBER ? (n) : (n) + 1)
#else
#define FONT_MEMBER(n) (n)
#endif
#define GLYPH(n) {DATA(FONT3DE, FONT_MEMBER(n), demo_buffer), END_LIST}

static ArchiveRead font_english_reads[][2] = {
    GLYPH(1),
    GLYPH(2),
    GLYPH(3),
    GLYPH(4),
    GLYPH(5),
    GLYPH(6),
    GLYPH(7),
    GLYPH(8),
    GLYPH(9),
    GLYPH(0),
    GLYPH(14),
    GLYPH(15),
    GLYPH(19),
    GLYPH(22),
    GLYPH(27),
    GLYPH(28),
    GLYPH(29),
    GLYPH(32),
    GLYPH(35),
    GLYPH(36),
    GLYPH(37),
    GLYPH(38),
    GLYPH(39),
    GLYPH(41),
    GLYPH(45),
    GLYPH(46),
    GLYPH(47),
    GLYPH(48),
    GLYPH(49),
    GLYPH(50),
    GLYPH(55),
    GLYPH(56),
    GLYPH(57),
    GLYPH(58),
    GLYPH(59),
    GLYPH(60),
    GLYPH(18),
    GLYPH(31),
    GLYPH(10),
    GLYPH(11),
    GLYPH(12),
    GLYPH(13),
    GLYPH(16),
    GLYPH(20),
    GLYPH(21),
    GLYPH(23),
    GLYPH(24),
    GLYPH(25),
    GLYPH(26),
    GLYPH(33),
#if defined(JGR_EU) || defined(JGR_JP)
    {DATA(FONT3DE, ADDED_GLYPH_MEMBER, demo_buffer), END_LIST},
#endif
    GLYPH(34),
    GLYPH(40),
    GLYPH(42),
    GLYPH(43),
    GLYPH(44),
    GLYPH(51),
    GLYPH(52),
    GLYPH(53),
    GLYPH(54),
    GLYPH(17),
    GLYPH(30),
};

#undef GLYPH
#undef FONT_MEMBER
#undef ADDED_GLYPH_MEMBER

ArchiveRead *font_english_loads[] = {
    font_english_reads[0],  font_english_reads[1],  font_english_reads[2],
    font_english_reads[3],  font_english_reads[4],  font_english_reads[5],
    font_english_reads[6],  font_english_reads[7],  font_english_reads[8],
    font_english_reads[9],  font_english_reads[10], font_english_reads[11],
    font_english_reads[12], font_english_reads[13], font_english_reads[14],
    font_english_reads[15], font_english_reads[16], font_english_reads[17],
    font_english_reads[18], font_english_reads[19], font_english_reads[20],
    font_english_reads[21], font_english_reads[22], font_english_reads[23],
    font_english_reads[24], font_english_reads[25], font_english_reads[26],
    font_english_reads[27], font_english_reads[28], font_english_reads[29],
    font_english_reads[30], font_english_reads[31], font_english_reads[32],
    font_english_reads[33], font_english_reads[34], font_english_reads[35],
    font_english_reads[36], font_english_reads[37], font_english_reads[38],
    font_english_reads[39], font_english_reads[40], font_english_reads[41],
    font_english_reads[42], font_english_reads[43], font_english_reads[44],
    font_english_reads[45], font_english_reads[46], font_english_reads[47],
    font_english_reads[48], font_english_reads[49], font_english_reads[50],
    font_english_reads[51], font_english_reads[52], font_english_reads[53],
    font_english_reads[54], font_english_reads[55], font_english_reads[56],
    font_english_reads[57], font_english_reads[58], font_english_reads[59],
    font_english_reads[60],
#if defined(JGR_EU) || defined(JGR_JP)
    font_english_reads[61],
#endif
};

#define JAPANESE_GLYPH(n) {DATA(FONT3DJ, n, demo_buffer), END_LIST}

static ArchiveRead font_japanese_reads[][2] = {
    JAPANESE_GLYPH(0),  JAPANESE_GLYPH(22), JAPANESE_GLYPH(60),
    JAPANESE_GLYPH(11), JAPANESE_GLYPH(39), JAPANESE_GLYPH(23),
    JAPANESE_GLYPH(13), JAPANESE_GLYPH(25), JAPANESE_GLYPH(15),
    JAPANESE_GLYPH(27), JAPANESE_GLYPH(17), JAPANESE_GLYPH(24),
    JAPANESE_GLYPH(14), JAPANESE_GLYPH(26), JAPANESE_GLYPH(16),
    JAPANESE_GLYPH(50), JAPANESE_GLYPH(67), JAPANESE_GLYPH(52),
    JAPANESE_GLYPH(69), JAPANESE_GLYPH(54), JAPANESE_GLYPH(71),
    JAPANESE_GLYPH(51), JAPANESE_GLYPH(68), JAPANESE_GLYPH(53),
    JAPANESE_GLYPH(70), JAPANESE_GLYPH(55), JAPANESE_GLYPH(6),
    JAPANESE_GLYPH(57), JAPANESE_GLYPH(8),  JAPANESE_GLYPH(59),
    JAPANESE_GLYPH(10), JAPANESE_GLYPH(56), JAPANESE_GLYPH(7),
    JAPANESE_GLYPH(58), JAPANESE_GLYPH(9),  JAPANESE_GLYPH(33),
    JAPANESE_GLYPH(35), JAPANESE_GLYPH(38), JAPANESE_GLYPH(34),
    JAPANESE_GLYPH(37), JAPANESE_GLYPH(18), JAPANESE_GLYPH(1),
    JAPANESE_GLYPH(40), JAPANESE_GLYPH(20), JAPANESE_GLYPH(3),
    JAPANESE_GLYPH(42), JAPANESE_GLYPH(12), JAPANESE_GLYPH(5),
    JAPANESE_GLYPH(44), JAPANESE_GLYPH(19), JAPANESE_GLYPH(2),
    JAPANESE_GLYPH(41), JAPANESE_GLYPH(21), JAPANESE_GLYPH(4),
    JAPANESE_GLYPH(43), JAPANESE_GLYPH(28), JAPANESE_GLYPH(30),
    JAPANESE_GLYPH(32), JAPANESE_GLYPH(29), JAPANESE_GLYPH(31),
    JAPANESE_GLYPH(63), JAPANESE_GLYPH(66), JAPANESE_GLYPH(64),
    JAPANESE_GLYPH(45), JAPANESE_GLYPH(47), JAPANESE_GLYPH(49),
    JAPANESE_GLYPH(46), JAPANESE_GLYPH(48), JAPANESE_GLYPH(61),
    JAPANESE_GLYPH(62), JAPANESE_GLYPH(36), JAPANESE_GLYPH(65)};

#undef JAPANESE_GLYPH

ArchiveRead *font_japanese_loads[] = {
    font_japanese_reads[0],  font_japanese_reads[1],  font_japanese_reads[2],
    font_japanese_reads[3],  font_japanese_reads[4],  font_japanese_reads[5],
    font_japanese_reads[6],  font_japanese_reads[7],  font_japanese_reads[8],
    font_japanese_reads[9],  font_japanese_reads[10], font_japanese_reads[11],
    font_japanese_reads[12], font_japanese_reads[13], font_japanese_reads[14],
    font_japanese_reads[15], font_japanese_reads[16], font_japanese_reads[17],
    font_japanese_reads[18], font_japanese_reads[19], font_japanese_reads[20],
    font_japanese_reads[21], font_japanese_reads[22], font_japanese_reads[23],
    font_japanese_reads[24], font_japanese_reads[25], font_japanese_reads[26],
    font_japanese_reads[27], font_japanese_reads[28], font_japanese_reads[29],
    font_japanese_reads[30], font_japanese_reads[31], font_japanese_reads[32],
    font_japanese_reads[33], font_japanese_reads[34], font_japanese_reads[35],
    font_japanese_reads[36], font_japanese_reads[37], font_japanese_reads[38],
    font_japanese_reads[39], font_japanese_reads[40], font_japanese_reads[41],
    font_japanese_reads[42], font_japanese_reads[43], font_japanese_reads[44],
    font_japanese_reads[45], font_japanese_reads[46], font_japanese_reads[47],
    font_japanese_reads[48], font_japanese_reads[49], font_japanese_reads[50],
    font_japanese_reads[51], font_japanese_reads[52], font_japanese_reads[53],
    font_japanese_reads[54], font_japanese_reads[55], font_japanese_reads[56],
    font_japanese_reads[57], font_japanese_reads[58], font_japanese_reads[59],
    font_japanese_reads[60], font_japanese_reads[61], font_japanese_reads[62],
    font_japanese_reads[63], font_japanese_reads[64], font_japanese_reads[65],
    font_japanese_reads[66], font_japanese_reads[67], font_japanese_reads[68],
    font_japanese_reads[69], font_japanese_reads[70], font_japanese_reads[71],
};

static ArchiveRead loading_reads[][2] = {
    {DATA(LOAD, 0, LOADING_BUFFER), END_LIST},
};

ArchiveRead *loading_loads[] = {
    loading_reads[0],
};

static ArchiveRead options_reads[][4] = {
    {
        TEXTURES(SYSOPTION, 2, option_buffer, sysoption_02_textures,
                 TEXTURE_MENU_SHARED),
        DATA(SYSOPTION, 1, option_buffer),
        DATA(SYSOPTION, 0, vmu_program),
        END_LIST,
    },
};

ArchiveRead *options_loads[] = {
    options_reads[0],
};

static ArchiveRead options_font_reads[][5] = {
    {
        TEXTURES(SYSOPTION, 2, option_buffer, sysoption_02_textures,
                 TEXTURE_SCENE),
        DATA(SYSOPTION, 1, option_buffer),
        DATA(SYSOPTION, 0, vmu_program),
        TEXTURES(FONTBASIC, 0, demo_buffer, font_textures_1, TEXTURE_SCENE),
        END_LIST,
    },
};

ArchiveRead *options_font_loads[] = {
    options_font_reads[0],
};

static ArchiveRead promo_graphics[] = {
    TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
    TEXTURES(PROMO, 0, demo_buffer, promo_00_textures, TEXTURE_SCENE),
    END_LIST,
};
static ArchiveRead promo_replay[] = {
    DATA(TESTPLAY, 0, REPLAY_BUFFER),
    END_LIST,
};

ArchiveRead *promo_loads[] = {
    promo_graphics,
    promo_replay,
};

static ArchiveRead font_main_reads[][2] = {
    {TEXTURES(FONTMAIN, 0, demo_buffer, font_textures_0, TEXTURE_SCENE),
     END_LIST},
};

ArchiveRead *font_main_loads[] = {
    font_main_reads[0],
};

static ArchiveRead tutorial_reads[][3] = {
    {
        TEXTURES(TUTORIAL, 1, demo_buffer, tutorial_01_textures, TEXTURE_SCENE),
        DATA(TUTORIAL, 0, tutorial_buffer),
        END_LIST,
    },
};

ArchiveRead *tutorial_loads[] = {
    tutorial_reads[0],
};

#define GRF_IMAGE(member, buffer) {DATA(GRF, member, buffer), END_LIST}
#define GRAFFITI_BANK(first, buffer)                                           \
    GRF_IMAGE((first) + 0, buffer), GRF_IMAGE((first) + 1, buffer),            \
        GRF_IMAGE((first) + 2, buffer), GRF_IMAGE((first) + 3, buffer),        \
        GRF_IMAGE((first) + 4, buffer), GRF_IMAGE((first) + 5, buffer),        \
        GRF_IMAGE((first) + 6, buffer), GRF_IMAGE((first) + 7, buffer),        \
        GRF_IMAGE((first) + 8, buffer), GRF_IMAGE((first) + 9, buffer),        \
        GRF_IMAGE((first) + 10, buffer), GRF_IMAGE((first) + 11, buffer),      \
        GRF_IMAGE((first) + 12, buffer), GRF_IMAGE((first) + 13, buffer),      \
        GRF_IMAGE((first) + 14, buffer), GRF_IMAGE((first) + 15, buffer),      \
        GRF_IMAGE((first) + 16, buffer), GRF_IMAGE((first) + 17, buffer),      \
        GRF_IMAGE((first) + 18, buffer), GRF_IMAGE((first) + 19, buffer),      \
        GRF_IMAGE((first) + 20, buffer), GRF_IMAGE((first) + 21, buffer),      \
        GRF_IMAGE((first) + 22, buffer), GRF_IMAGE((first) + 23, buffer),      \
        GRF_IMAGE((first) + 24, buffer), GRF_IMAGE((first) + 25, buffer),      \
        GRF_IMAGE((first) + 26, buffer), GRF_IMAGE((first) + 27, buffer),      \
        GRF_IMAGE((first) + 28, buffer), GRF_IMAGE((first) + 29, buffer),      \
        GRF_IMAGE((first) + 30, buffer), GRF_IMAGE((first) + 31, buffer),      \
        GRF_IMAGE((first) + 32, buffer), GRF_IMAGE((first) + 33, buffer)
#define CREDIT_PANELS(buffer)                                                  \
    GRF_IMAGE(107, buffer), GRF_IMAGE(108, buffer), GRF_IMAGE(109, buffer),    \
        GRF_IMAGE(110, buffer), GRF_IMAGE(111, buffer),                        \
        GRF_IMAGE(112, buffer), GRF_IMAGE(113, buffer),                        \
        GRF_IMAGE(114, buffer), GRF_IMAGE(115, buffer),                        \
        GRF_IMAGE(116, buffer), GRF_IMAGE(117, buffer),                        \
        GRF_IMAGE(118, buffer), GRF_IMAGE(119, buffer),                        \
        GRF_IMAGE(120, buffer), GRF_IMAGE(121, buffer),                        \
        GRF_IMAGE(122, buffer), GRF_IMAGE(123, buffer),                        \
        GRF_IMAGE(124, buffer), GRF_IMAGE(125, buffer), GRF_IMAGE(126, buffer)

static ArchiveRead graffiti_reads[][2] = {
    GRAFFITI_BANK(5, CAPTURE_RECT_C),  GRAFFITI_BANK(39, CAPTURE_RECT_B),
    GRAFFITI_BANK(73, CAPTURE_RECT_A), GRF_IMAGE(0, CAPTURE_TILE_BUFFER),
    GRF_IMAGE(1, CAPTURE_TILE_BUFFER), GRF_IMAGE(2, CAPTURE_TILE_BUFFER),
    GRF_IMAGE(4, CAPTURE_TILE_BUFFER), GRF_IMAGE(3, CAPTURE_TILE_BUFFER),
    CREDIT_PANELS(CAPTURE_SQUARE_C),   CREDIT_PANELS(CAPTURE_SQUARE_B),
    CREDIT_PANELS(CAPTURE_SQUARE_A),
};

#undef GRF_IMAGE
#undef GRAFFITI_BANK
#undef CREDIT_PANELS

ArchiveRead *graffiti_loads[] = {
    graffiti_reads[0],   graffiti_reads[1],   graffiti_reads[2],
    graffiti_reads[3],   graffiti_reads[4],   graffiti_reads[5],
    graffiti_reads[6],   graffiti_reads[7],   graffiti_reads[8],
    graffiti_reads[9],   graffiti_reads[10],  graffiti_reads[11],
    graffiti_reads[12],  graffiti_reads[13],  graffiti_reads[14],
    graffiti_reads[15],  graffiti_reads[16],  graffiti_reads[17],
    graffiti_reads[18],  graffiti_reads[19],  graffiti_reads[20],
    graffiti_reads[21],  graffiti_reads[22],  graffiti_reads[23],
    graffiti_reads[24],  graffiti_reads[25],  graffiti_reads[26],
    graffiti_reads[27],  graffiti_reads[28],  graffiti_reads[29],
    graffiti_reads[30],  graffiti_reads[31],  graffiti_reads[32],
    graffiti_reads[33],  graffiti_reads[34],  graffiti_reads[35],
    graffiti_reads[36],  graffiti_reads[37],  graffiti_reads[38],
    graffiti_reads[39],  graffiti_reads[40],  graffiti_reads[41],
    graffiti_reads[42],  graffiti_reads[43],  graffiti_reads[44],
    graffiti_reads[45],  graffiti_reads[46],  graffiti_reads[47],
    graffiti_reads[48],  graffiti_reads[49],  graffiti_reads[50],
    graffiti_reads[51],  graffiti_reads[52],  graffiti_reads[53],
    graffiti_reads[54],  graffiti_reads[55],  graffiti_reads[56],
    graffiti_reads[57],  graffiti_reads[58],  graffiti_reads[59],
    graffiti_reads[60],  graffiti_reads[61],  graffiti_reads[62],
    graffiti_reads[63],  graffiti_reads[64],  graffiti_reads[65],
    graffiti_reads[66],  graffiti_reads[67],  graffiti_reads[68],
    graffiti_reads[69],  graffiti_reads[70],  graffiti_reads[71],
    graffiti_reads[72],  graffiti_reads[73],  graffiti_reads[74],
    graffiti_reads[75],  graffiti_reads[76],  graffiti_reads[77],
    graffiti_reads[78],  graffiti_reads[79],  graffiti_reads[80],
    graffiti_reads[81],  graffiti_reads[82],  graffiti_reads[83],
    graffiti_reads[84],  graffiti_reads[85],  graffiti_reads[86],
    graffiti_reads[87],  graffiti_reads[88],  graffiti_reads[89],
    graffiti_reads[90],  graffiti_reads[91],  graffiti_reads[92],
    graffiti_reads[93],  graffiti_reads[94],  graffiti_reads[95],
    graffiti_reads[96],  graffiti_reads[97],  graffiti_reads[98],
    graffiti_reads[99],  graffiti_reads[100], graffiti_reads[101],
    graffiti_reads[102], graffiti_reads[103], graffiti_reads[104],
    graffiti_reads[105], graffiti_reads[106], graffiti_reads[107],
    graffiti_reads[108], graffiti_reads[109], graffiti_reads[110],
    graffiti_reads[111], graffiti_reads[112], graffiti_reads[113],
    graffiti_reads[114], graffiti_reads[115], graffiti_reads[116],
    graffiti_reads[117], graffiti_reads[118], graffiti_reads[119],
    graffiti_reads[120], graffiti_reads[121], graffiti_reads[122],
    graffiti_reads[123], graffiti_reads[124], graffiti_reads[125],
    graffiti_reads[126], graffiti_reads[127], graffiti_reads[128],
    graffiti_reads[129], graffiti_reads[130], graffiti_reads[131],
    graffiti_reads[132], graffiti_reads[133], graffiti_reads[134],
    graffiti_reads[135], graffiti_reads[136], graffiti_reads[137],
    graffiti_reads[138], graffiti_reads[139], graffiti_reads[140],
    graffiti_reads[141], graffiti_reads[142], graffiti_reads[143],
    graffiti_reads[144], graffiti_reads[145], graffiti_reads[146],
    graffiti_reads[147], graffiti_reads[148], graffiti_reads[149],
    graffiti_reads[150], graffiti_reads[151], graffiti_reads[152],
    graffiti_reads[153], graffiti_reads[154], graffiti_reads[155],
    graffiti_reads[156], graffiti_reads[157], graffiti_reads[158],
    graffiti_reads[159], graffiti_reads[160], graffiti_reads[161],
    graffiti_reads[162], graffiti_reads[163], graffiti_reads[164],
    graffiti_reads[165], graffiti_reads[166],
};

static ArchiveRead sound_banks[][2] = {
    {BANK(5, SOSB, 0), END_LIST},       {BANK(6, SOSB, 1), END_LIST},
    {BANK(8, SOSB, 1), END_LIST},       {BANK(10, SOSB, 1), END_LIST},
    {BANK(12, SOSB, 1), END_LIST},      {BANK(14, SOSB, 1), END_LIST},
    {BANK(16, SOSB, 1), END_LIST},      {BANK(18, SOSB, 1), END_LIST},
    {BANK(20, SOSB, 1), END_LIST},      {BANK(22, SOSB, 1), END_LIST},
    {BANK(24, SOSB, 1), END_LIST},      {BANK(26, SOSB, 1), END_LIST},
    {BANK(28, SOSB, 1), END_LIST},      {BANK(30, SOSB, 1), END_LIST},
    {BANK(34, SOSB, 1), END_LIST},      {BANK(32, SOSB, 1), END_LIST},
    {BANK(6, SOSB, 2), END_LIST},       {BANK(9, SOSB, 2), END_LIST},
    {BANK(11, SOSB, 2), END_LIST},      {BANK(13, SOSB, 2), END_LIST},
    {BANK(15, SOSB, 2), END_LIST},      {BANK(17, SOSB, 2), END_LIST},
    {BANK(19, SOSB, 2), END_LIST},      {BANK(21, SOSB, 2), END_LIST},
    {BANK(23, SOSB, 2), END_LIST},      {BANK(25, SOSB, 2), END_LIST},
    {BANK(27, SOSB, 2), END_LIST},      {BANK(29, SOSB, 2), END_LIST},
    {BANK(31, SOSB, 2), END_LIST},      {BANK(35, SOSB, 2), END_LIST},
    {BANK(33, SOSB, 2), END_LIST},      {ALT_BANK(36, SOSB, -1), END_LIST},
    {ALT_BANK(37, SOSB, -1), END_LIST}, {ALT_BANK(39, SOSB, -1), END_LIST},
    {ALT_BANK(40, SOSB, -1), END_LIST}, {ALT_BANK(41, SOSB, -1), END_LIST},
    {ALT_BANK(42, SOSB, -1), END_LIST}, {ALT_BANK(43, SOSB, -1), END_LIST},
    {BANK(44, SOSB, 2), END_LIST},      {BANK(44, SOSB, 3), END_LIST},
    {BANK(44, SOSB, 4), END_LIST},      {BANK(45, SOSB, 2), END_LIST},
    {BANK(45, SOSB, 3), END_LIST},      {BANK(45, SOSB, 4), END_LIST},
    {BANK(48, SOSB, 2), END_LIST},      {BANK(48, SOSB, 3), END_LIST},
    {BANK(48, SOSB, 4), END_LIST},      {ALT_BANK(46, SOSB, -1), END_LIST},
    {ALT_BANK(47, SOSB, -1), END_LIST}, {ALT_BANK(50, SOSB, -1), END_LIST},
    {ALT_BANK(49, SOSB, -1), END_LIST}, {ALT_BANK(51, SOSB, -1), END_LIST},
    {ALT_BANK(52, SOSB, -1), END_LIST}, {ALT_BANK(53, SOSB, -1), END_LIST},
    {ALT_BANK(54, SOSB, -1), END_LIST}, {ALT_BANK(55, SOSB, -1), END_LIST},
    {ALT_BANK(56, SOSB, -1), END_LIST},
};

/* the lists of sound_loads[55], CHANNEL_ZAKO's row (sound/effect_banks.h). the
 * second list, only in De La, reads the member that De La's E_SND_SE.AFS
 * adds. no table here points at it */
static ArchiveRead zako_banks[][2] = {
    {ALT_BANK(58, SOSB, -1), END_LIST},
#ifdef JGR_JP
    {ALT_BANK(ADDED_SOUND_MEMBER, SOSB, -1), END_LIST},
#endif
};

static ArchiveRead game_banks[][2] = {
    {ALT_BANK(57, SOSB, -1), END_LIST}, {ALT_BANK(38, SOSB, -1), END_LIST},
    {BANK(59, SOSB, 0), END_LIST},      {BANK(60, SOSB, 1), END_LIST},
    {BANK(61, SOSB, 2), END_LIST},      {BANK(62, SOSB, 6), END_LIST},
    {BANK(63, SOSB, 6), END_LIST},      {BANK(64, SOSB, 6), END_LIST},
    {BANK(65, SOSB, 6), END_LIST},      {BANK(65, SOSB, 6), END_LIST},
};

static ArchiveRead sound_pairs[][3] = {
    {BANK(66, SMSB, 1), BANK(72, SMPB, 1), END_LIST},
    {BANK(71, SMSB, 0), BANK(77, SMPB, 0), END_LIST},
    {BANK(67, SMSB, 2), BANK(73, SMPB, 2), END_LIST},
    {BANK(68, SMSB, 2), BANK(74, SMPB, 2), END_LIST},
    {BANK(69, SMSB, 2), BANK(75, SMPB, 2), END_LIST},
    {BANK(70, SMSB, 2), BANK(76, SMPB, 2), END_LIST},
    {BANK(67, SMSB, 2), BANK(73, SMPB, 2), END_LIST},
    {BANK(67, SMSB, 2), BANK(73, SMPB, 2), END_LIST},
    {BANK(79, SFPB, 0), BANK(78, SFOB, 0), END_LIST},
};

ArchiveRead *sound_loads[] = {
    sound_banks[0],  sound_banks[1],  sound_banks[2],  sound_banks[3],
    sound_banks[4],  sound_banks[5],  sound_banks[6],  sound_banks[7],
    sound_banks[8],  sound_banks[9],  sound_banks[10], sound_banks[11],
    sound_banks[12], sound_banks[13], sound_banks[16], sound_banks[17],
    sound_banks[18], sound_banks[19], sound_banks[20], sound_banks[21],
    sound_banks[22], sound_banks[23], sound_banks[24], sound_banks[25],
    sound_banks[26], sound_banks[27], sound_banks[28], sound_banks[31],
    sound_banks[32], sound_banks[33], sound_banks[34], sound_banks[35],
    sound_banks[36], sound_banks[37], sound_banks[38], sound_banks[39],
    sound_banks[40], sound_banks[41], sound_banks[42], sound_banks[43],
    sound_banks[47], sound_banks[48], sound_banks[44], sound_banks[45],
    sound_banks[46], sound_banks[49], sound_banks[50], sound_banks[51],
    sound_banks[52], sound_banks[53], sound_banks[54], sound_banks[55],
    sound_banks[56], game_banks[0],   game_banks[1],   zako_banks[0],
    game_banks[2],   game_banks[3],   game_banks[4],   game_banks[5],
    game_banks[6],   game_banks[7],   sound_pairs[0],  sound_pairs[1],
    sound_pairs[2],  sound_pairs[3],  sound_pairs[4],  sound_pairs[5],
    sound_pairs[8],  sound_banks[14], sound_banks[15], sound_banks[29],
    sound_banks[30], game_banks[8],   game_banks[9],   sound_pairs[6],
    sound_pairs[7],
};

#ifdef JGR_JP
void restore_zako_sound(void)
{
    sound_loads[CHANNEL_ZAKO] = zako_banks[0];
}
#endif

ArchiveRead *archive_index[168] = {
    logo_reads[0],          title_reads[0],
    title_logo_reads[0],    garage_reads[0],
    mark_editor_reads[0],   player_reads[0],
    player_reads[1],        0,
    shibuya_reads,          kogane_reads,
    benten_reads,           mission_data_reads[0],
    mission_data_reads[1],  mission_data_reads[2],
    mission_data_reads[3],  mission_data_reads[4],
    mission_data_reads[5],  mission_data_reads[6],
    mission_data_reads[7],  mission_data_reads[8],
    mission_data_reads[9],  mission_data_reads[10],
    mission_data_reads[11], mission_data_reads[12],
    mission_data_reads[13], mission_data_reads[14],
    mission_data_reads[15], mission_data_reads[16],
    mission_data_reads[17], mission_data_reads[18],
    mission_data_reads[19], mission_data_reads[20],
    mission_data_reads[21], mission_data_reads[22],
    mission_data_reads[23], mission_data_reads[24],
    mission_data_reads[25], mission_data_reads[26],
    mission_data_reads[27], mission_data_reads[28],
    mission_data_reads[29], mission_data_reads[30],
    mission_data_reads[31], mission_data_reads[32],
    mission_data_reads[33], mission_data_reads[34],
    mission_data_reads[35], mission_data_reads[36],
    mission_data_reads[37], mission_data_reads[38],
    mission_data_reads[39], mission_data_reads[40],
    mission_data_reads[41], mission_data_reads[42],
    mission_data_reads[43], mission_set_reads[0],
    mission_set_reads[1],   mission_set_reads[2],
    mission_set_reads[3],   mission_set_reads[4],
    mission_set_reads[5],   mission_set_reads[6],
    mission_set_reads[7],   mission_set_reads[8],
    mission_set_reads[9],   mission_set_reads[10],
    mission_set_reads[11],  mission_set_reads[12],
    mission_set_reads[13],  mission_set_reads[14],
    mission_set_reads[15],  mission_set_reads[16],
    mission_set_reads[17],  mission_set_reads[18],
    mission_set_reads[19],  mission_set_reads[20],
    mission_set_reads[21],  mission_set_reads[22],
    mission_set_reads[23],  mission_set_reads[24],
    mission_set_reads[25],  mission_set_reads[26],
    mission_set_reads[27],  mission_set_reads[28],
    mission_set_reads[29],  mission_set_reads[30],
    mission_set_reads[31],  mission_set_reads[32],
    mission_set_reads[33],  mission_set_reads[34],
    mission_set_reads[35],  mission_set_reads[36],
    mission_set_reads[37],  mission_set_reads[38],
    mission_set_reads[39],  mission_set_reads[40],
    mission_set_reads[41],  mission_set_reads[42],
    mission_set_reads[43],  mission_set_reads[44],
    mission_set_reads[45],  mission_set_reads[46],
    mission_set_reads[47],  mission_set_reads[48],
    mission_set_reads[49],  mission_set_reads[50],
    mission_set_reads[51],  mission_set_reads[52],
    mission_set_reads[53],  mission_set_reads[54],
    mission_set_reads[55],  mission_set_reads[56],
    mission_set_reads[57],  mission_set_reads[58],
    mission_set_reads[59],  mission_set_reads[60],
    mission_set_reads[61],  mission_set_reads[62],
    mission_set_reads[63],  demo_reads[0],
    event_reads[0],         event_reads[1],
    event_reads[3],         event_reads[5],
    event_reads[6],         event_reads[7],
    event_reads[8],         event_reads[17],
    event_reads[18],        event_reads[19],
    event_reads[20],        event_reads[21],
    event_reads[23],        event_reads[24],
    event_reads[25],        event_reads[26],
    event_reads[27],        event_reads[28],
    event_reads[29],        event_reads[31],
    event_reads[32],        event_reads[33],
    event_reads[34],        event_reads[37],
    event_reads[38],        event_reads[39],
    event_reads[42],        event_reads[45],
    event_reads[46],        event_reads[47],
    event_reads[54],        event_reads[55],
    event_reads[56],        event_reads[57],
    event_reads[58],        event_reads[59],
    event_reads[60],        event_reads[61],
    event_reads[64],        event_reads[65],
    event_reads[67],        event_reads[68],
    event_reads[69],        replay_reads[0],
    replay_reads[1],        replay_reads[2],
    promo_graphics,         promo_replay,
};
