#ifndef JGR_ARCHIVE_REQUESTS_H
#define JGR_ARCHIVE_REQUESTS_H

#include "archives/archives.h"

/* the ID load_partitions loads a partition under, and the partition's index in
 * every set of archives (archives.h). each set names its own file for an ID */
enum PartitionId {
    PART_SEGALOGO,
    PART_TITLE,
    PART_GAME,
    PART_ETC,
    PART_PLAYER,
    PART_STAGE1,
    PART_STAGE1TXP_ALL,
    PART_STAGE1TXP_AREA1,
    PART_STAGE1TXP_AREA2,
    PART_STAGE1TXP_AREA3,
    PART_STAGE1TXP_AREA4,
    PART_STAGE2,
    PART_STAGE2TXP_ALL,
    PART_STAGE2TXP_AREA1,
    PART_STAGE2TXP_AREA2,
    PART_STAGE2TXP_AREA3,
    PART_STAGE2TXP_AREA4,
    PART_STAGE3,
    PART_STAGE3TXP_ALL,
    PART_STAGE3TXP_ZONE1,
    PART_STAGE3TXP_ZONE2,
    PART_GARAGE,
    PART_FONTMAIN,
    PART_FONTBASIC,
    PART_FONTSIMPLE,
    PART_ENEMY,
    PART_GRF,
    PART_MISSIONDATA,
    PART_MISSIONSET,
    PART_E_SND_SE,
    PART_E_SND_MUSEN,
    PART_SND_DJTALK,
    PART_DEMO01,
    PART_DEMO02,
    PART_DEMO03,
    PART_DEMO04,
    PART_DEMO05,
    PART_DEMO06,
    PART_DEMO07,
    PART_DEMO08,
    PART_DEMO09,
    PART_DEMO10,
    PART_DEMO11,
    PART_DEMO12,
    PART_DEMO13,
    PART_DEMO14,
    PART_DEMO15,
    PART_DEMO16,
    PART_DEMO17,
    PART_DEMO18,
    PART_DEMO19,
    PART_DEMO20,
    PART_DEMO21,
    PART_DEMO22,
    PART_DEMO23,
    PART_DEMO24,
    PART_DEMO25,
    PART_DEMO26,
    PART_DEMO27,
    PART_DEMO28,
    PART_DEMO29,
    PART_DEMO30,
    PART_DEMO31,
    PART_DEMO32,
    PART_DEMO33,
    PART_DEMO34,
    PART_DEMO35,
    PART_EVENT,
    PART_TESTPLAY,
    PART_PROMO,
    PART_PLAYDEMO,
    PART_MARKEDIT,
    PART_FONT3DTEX,
    PART_FONT3DE,
    PART_FONT3DJ,
    PART_LOAD,
    PART_SYSOPTION,
    PART_STAGELAST,
    PART_STAGE5,
    PART_STAGE6,
    PART_STAGECHK,
    PART_TUTORIAL,
};

/* the command of a TransitionStep (task/transition.h). each names a table
 * below, whose row setup_transition (dispatch.c) takes by the step's value */
enum TransitionCommand {
    LOAD_LOGO,
    LOAD_TITLE,
    LOAD_TITLE_LOGO,
    LOAD_GARAGE,
    LOAD_MARK_EDITOR,
    LOAD_PLAYER,
    LOAD_EFFECTS,
    LOAD_RIVAL,
    LOAD_SECOND_PLAYER,
    LOAD_PLAYER_SLOT0,
    LOAD_PLAYER_SLOT1,
    LOAD_PLAYER_SLOT2,
    LOAD_PLAYER_SLOT3,
    LOAD_ENEMY,
    LOAD_STAGE,
    LOAD_DEMO,
    LOAD_EVENT,
    LOAD_MISSION_DATA,
    LOAD_MISSION_SET,
    LOAD_REPLAY,
    LOAD_STAGE1_AREA,
    LOAD_STAGE2_AREA,
    LOAD_STAGE3_ZONE,
    LOAD_FONT_TEXTURE,
    LOAD_FONT_JAPANESE,
    LOAD_FONT_ENGLISH,
    LOAD_PROMO,
    LOAD_GRAFFITI,
    LOAD_LOADING,
    LOAD_OPTIONS,
    LOAD_OPTIONS_FONT,
    LOAD_SOUND,
    LOAD_FONT_MAIN,
    LOAD_TUTORIAL,
};

/* a texture list's entry: list->textures[number]. a ref with a null list ends
 * a batch's refs */
typedef struct {
    TextureList *list;
    unsigned number;
} TextureRef;

/* an image, and refs, the list entries it fills. a table of batches ends at a
 * null refs */
typedef struct TextureBatch {
    TextureRef *refs;
    void *image;
} TextureBatch;

/* what process_transition does with a member once it has read it */
enum ReadMode {
    READ_TEXTURES = 0, /* load textures.bindings */
    READ_STAGE_TEXTURES = 1, /* load textures.batches */
    READ_DATA = 2, /* nothing more */
    READ_BANK = 4, /* download it to the sound driver */
    READ_BANK_ALT = 5, /* the same, as the transition's bank_slot */
    READ_PLAYER = 6, /* relocate the PlayerFile */
    READ_PLAYER_TEXTURES = 7, /* relocate a PlayerTextureFile, load its lists */
    READ_EFFECT_TEXTURES = 8 /* relocate EFFECT_TEXTURES, load its lists */
};

/* one read of a read list: member of partition, read to destination */
typedef struct {
    int partition, member;
    /* READ_BANK and READ_BANK_ALT read to option_buffer instead */
    union {
        unsigned char *bytes;
        struct PlayerFile *player;
        struct PlayerTextureFile *player_textures;
    } destination;
    /* a READ_TEXTURES read's lists, or a READ_STAGE_TEXTURES read's batches.
     * their images lie in the member's bytes at destination. null for any
     * other mode */
    ArchiveTextures textures;
    /* the group the textures load under: a TextureGroup, or for
     * READ_STAGE_TEXTURES a BatchGroup (archives.h) */
    int group;
    unsigned mode;
    unsigned bank_type; /* for a bank read, SOSB to SFOB (read_list.h) */
    signed char bank_slot; /* the bank number a READ_BANK read downloads to */
} ArchiveRead;

/* FONT3DTEX's member count, and each member's image count */
enum { FONT3D_TEXTURE_COUNT = 128, FONT3D_IMAGES = 3 };

/* the textures of one FONT3DTEX member. bindings holds list, then the null
 * list that ends a TextureBinding table */
typedef struct {
    TextureName names[FONT3D_IMAGES];
    TextureList list;
    void *images[FONT3D_IMAGES];
    TextureBinding bindings[2];
} FontTextureSet;

/* the textures of each FONT3DTEX member, by member number */
extern FontTextureSet letter_textures[FONT3D_TEXTURE_COUNT];

/* each TransitionCommand's table of read lists, by a step's value. a read
 * list is an array of ArchiveRead ended by END_LIST (read_list.h). nothing
 * checks the value against the table's length, and nothing checks a row for
 * null. logo_loads[2] and title_loads[1] are null */
extern ArchiveRead *logo_loads[3];
extern ArchiveRead *title_loads[2];
extern ArchiveRead *title_logo_loads[1];
extern ArchiveRead *garage_loads[1];
extern ArchiveRead *mark_editor_loads[1];

/* player_loads' rows are by enum SkaterId (player/skater.h). each is a
 * PLAYER_PAIR (read_list.h) into PLAYER_SLOT_0, and SKATER_STAND_IN's row reads
 * SKATER_BEAT's pair. rival_loads reads rows 10 to 15's pairs into
 * PLAYER_SLOT_1, and second_player_loads rows 0 to 9's. player_slotN_loads
 * reads rows 0 to 9's into PLAYER_SLOT_N */
extern ArchiveRead *player_loads[17];
extern ArchiveRead *effects_loads[1];
extern ArchiveRead *rival_loads[6];
extern ArchiveRead *second_player_loads[10];
extern ArchiveRead *player_slot0_loads[10];
extern ArchiveRead *player_slot1_loads[10];
extern ArchiveRead *player_slot2_loads[10];
extern ArchiveRead *player_slot3_loads[10];

/* rows by bank ID (enemy_cache.h). a row's destinations are 0 until
 * assign_enemy_slot (enemy/enemy_slots.c) points them at the bank's slot */
extern ArchiveRead *enemy_loads[23];

/* rows 0 to 6 each read a whole stage, by enum StageGroup (task/stage.h).
 * rows 7 to 18 split each group up to STAGE_GRIND_SQUARE in two. a pair's
 * first row reads the data members, and its second the textures and GAME
 * member 0 */
extern ArchiveRead *stage_loads[19];
/* row n reads partition PART_DEMO01 + n */
extern ArchiveRead *demo_loads[35];
/* row n reads EVENT member 2n */
extern ArchiveRead *event_loads[87];
/* row n of each reads member n of its partition */
extern ArchiveRead *mission_data_loads[53];
extern ArchiveRead *mission_set_loads[64];
extern ArchiveRead *replay_loads[PLAYDEMO_COUNT];

/* row n loads area or zone n. the archive names count from 1, so zone 0
 * reads STAGE3TXP_ZONE1. relocate_area_textures
 * (task/attract_areas.c) moves a row's destinations and images to its loader's
 * buffer before the row is read. the destinations the rows give go unread */
extern ArchiveRead *stage1_area_loads[4];
extern ArchiveRead *stage2_area_loads[4];
extern ArchiveRead *stage3_zone_loads[2];

/* font_texture_loads[n] loads FONT3DTEX member n into letter_textures[n].
 * font_japanese_loads[i] reads the glyph whose code is font3d_japanese_codes'
 * entry i (hud/font3d.h). font_english_loads[i] reads that of
 * font3d_english_codes' entry i */
extern ArchiveRead *font_texture_loads[FONT3D_TEXTURE_COUNT];
extern ArchiveRead *font_japanese_loads[72];
extern ArchiveRead *font_english_loads[FONT3DE_COUNT];

extern ArchiveRead *promo_loads[2];
/* rows by enum GraffitiBank (task/transition.h), as texture_transition.c
 * numbers them. capture lists C, B and A have GRAFFITI_PER_SIZE rows of
 * graffiti each. the five GRF_STAGE rows follow, then CREDITS_PANEL_COUNT rows
 * of credits panels for each list */
extern ArchiveRead *graffiti_loads[167];
extern ArchiveRead *loading_loads[1];
extern ArchiveRead *options_loads[1];
extern ArchiveRead *options_font_loads[1];

#ifdef JGR_JP
/* point sound_loads[55] at the list it starts with, which reads member 58 as
 * an ALT_BANK. init_stage calls this, and nothing else in the program writes
 * the row */
void restore_zako_sound(void);
#endif
/* LOAD_SOUND's rows. a row downloads one bank, or a pair. a pair is a MIDI
 * sequence and program bank, or an effect program and output bank.
 * EffectChannel (sound/effect_banks.h) names rows 27 to 55 */
extern ArchiveRead *sound_loads[77];

extern ArchiveRead *font_main_loads[1];
extern ArchiveRead *tutorial_loads[1];

/* 168 of requests.c's read lists, with a null at index 7. nothing in the
 * program reads the table */
extern ArchiveRead *archive_index[168];

#endif
