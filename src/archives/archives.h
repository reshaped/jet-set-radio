#ifndef JGR_ARCHIVES_H
#define JGR_ARCHIVES_H

#include "textures/texture.h"

/* a set is a row of archives, one for each partition. the two limited sets
 * name no archive for 52 of the 82 partitions, and localized_archives points at
 * neither */
enum ArchiveSet {
    ARCHIVE_JAPAN,
    ARCHIVE_EUROPE,
    ARCHIVE_EUROPE_LIMITED,
    ARCHIVE_USA,
    ARCHIVE_USA_LIMITED,
    ARCHIVE_GERMANY,
    ARCHIVE_FRANCE,
    ARCHIVE_SPAIN,
    ARCHIVE_SETS
};

enum { PARTITION_COUNT = 82 };

/* the member counts of the PLAYDEMO, E_SND_SE and FONT3DE partitions, which
 * differ between releases */
#ifdef JGR_JP
enum { PLAYDEMO_COUNT = 6, SND_SE_COUNT = 81 };
#else
enum { PLAYDEMO_COUNT = 5, SND_SE_COUNT = 80 };
#endif

#if defined(JGR_EU) || defined(JGR_JP)
enum { FONT3DE_COUNT = 62 };
#else
enum { FONT3DE_COUNT = 61 };
#endif

/* a partition of a set: its archive's file name, and the most members to list
 * from it. load_partitions skips a partition whose member_count is 0 */
typedef struct {
    char *name;
    int member_count;
} Partition;

/* the group a read's whole texture lists load under, which
 * release_list_textures releases them by. enemy slot n's lists load under
 * ENEMY_TEXTURE_GROUP + n (enemy_cache.h). slot 0 thus shares TEXTURE_MENU, and
 * slot 1 TEXTURE_MENU_SHARED. the RELEASE values only release:
 * TEXTURE_RELEASE_ALL every group, and TEXTURE_RELEASE_ENEMIES every group from
 * TEXTURE_MENU up */
enum TextureGroup {
    TEXTURE_TITLE = 1,
    TEXTURE_SCENE = 2,
    TEXTURE_FONT3D = 3,
    TEXTURE_RELEASE_ALL = 4,
    TEXTURE_PLAYER = 5,
    TEXTURE_RIVAL = 6,
    TEXTURE_MENU = 7,
    TEXTURE_MENU_SHARED = 8,
    TEXTURE_RELEASE_ENEMIES = 12
};

/* the group a read's batches load under, for release_batch_textures to
 * release them by. BATCH_RELEASE_ALL is only for releasing, and releases every
 * group */
enum BatchGroup {
    BATCH_STAGE = 1,
    BATCH_AREA_1,
    BATCH_AREA_2,
    BATCH_AREA_3,
    BATCH_AREA_4,
    BATCH_RELEASE_ALL = 9
};

enum { ARCHIVE_SLOTS = 20 };

/* the textures of a read. bindings is a table of whole texture lists, ended by
 * a null list. batches is a table of images, each with the list entries it
 * fills, ended by a null refs */
typedef union {
    TextureBinding *bindings;
    struct TextureBatch *batches;
} ArchiveTextures;

/* a record of the textures one read loaded, kept to release them by group. the
 * slot is free while active is 0. textures points at the read's own table */
typedef struct {
    unsigned group;
    ArchiveTextures textures;
    int active;
} ArchiveSlot;

/* partition_info's size in words: that of one ADXF table for
 * PARTITION_FILE_CAPACITY members. a table is a header of
 * PARTITION_HEADER_WORDS words and 16-bit counts of sectors. the counts are the
 * first member's offset and each member's size, and end on a word boundary */
#define PARTITION_HEADER_WORDS 5
enum {
    PARTITION_FILE_CAPACITY = 4096,
    PARTITION_INFO_WORDS =
        PARTITION_HEADER_WORDS + (PARTITION_FILE_CAPACITY + 2) / 2
};
/* the tables of the partitions load_partitions loads, one after another */
extern unsigned partition_info[PARTITION_INFO_WORDS];

/* the reads whose textures are loaded. list_slots records the reads of
 * whole lists, and batch_slots the reads of batches. a read that finds no
 * slot free never returns (add_list_slot, add_batch_slot) */
extern ArchiveSlot list_slots[ARCHIVE_SLOTS], batch_slots[ARCHIVE_SLOTS];

/* archives[set][id] is partition id of a set, by enum ArchiveSet and enum
 * PartitionId (requests.h) */
extern Partition archives[ARCHIVE_SETS][PARTITION_COUNT];
/* each language's set, by enum Language. English is ARCHIVE_USA in the US game
 * and ARCHIVE_EUROPE in the others. Italian is ARCHIVE_EUROPE */
extern Partition *localized_archives[];

/* load every partition of language's set whose member_count isn't 0. the
 * tables go into partition_info, each after the one before. no load's result
 * is checked. every slot of list_slots and batch_slots is then marked
 * free, with no texture released */
void load_partitions(void);

/* make \JETRADIO the current directory, then create the sound, effects and
 * sound test tasks with no parent */
void init_game_files(void);

#endif
