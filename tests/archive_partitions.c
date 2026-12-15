#include <assert.h>
#include <string.h>
#include "archives/requests.h"
#include "text/text.h"

int language;
ArchiveSlot list_slots[ARCHIVE_SLOTS], batch_slots[ARCHIVE_SLOTS];

static Partition *table;
static int next_id, loaded, offset, size;

static int next_partition(void)
{
    while (next_id < PARTITION_COUNT && !table[next_id].member_count) {
        ++next_id;
    }
    return next_id;
}

int ADXF_LoadPartition(int id, char *name, void *info, int count)
{
    assert(!size && id == next_partition() && id < PARTITION_COUNT);
    assert(name == table[id].name && count == table[id].member_count &&
           count > 0);
    assert(info == (unsigned char *)partition_info + offset);
    /* the table ADXF_LoadPartition writes is a 20-byte ADXF_PTINFO and
     * count + 1 halfwords. the first halfword is the first member's sector,
     * and each after it a member's size in sectors. the table's size rounds
     * up to a multiple of 4 bytes */
    size = (20 + 2 * (count + 1) + 3) & ~3;
    assert(offset + size <= (int)sizeof(partition_info));
    ++loaded;
    return 0;
}

int ADXF_GetPtinfoSize(int id)
{
    int bytes = size;
    assert(bytes && id == next_id);
    offset += bytes;
    size = 0;
    ++next_id;
    return bytes;
}

int main(void)
{
    TextureBinding bindings[ARCHIVE_SLOTS];
    TextureBatch batches[ARCHIVE_SLOTS];
    /* each language's ArchiveSet */
#if defined(JGR_EU) || defined(JGR_JP)
    static const int sets[LANGUAGE_COUNT] = {ARCHIVE_JAPAN,   ARCHIVE_EUROPE,
                                             ARCHIVE_GERMANY, ARCHIVE_FRANCE,
                                             ARCHIVE_SPAIN,   ARCHIVE_EUROPE};
    static const char *const loading[] = {"E_LOAD.AFS", "E_LOAD.AFS",
                                          "G_LOAD.AFS", "F_LOAD.AFS",
                                          "S_LOAD.AFS", "E_LOAD.AFS"};
#else
    static const int sets[LANGUAGE_COUNT] = {ARCHIVE_JAPAN,   ARCHIVE_USA,
                                             ARCHIVE_GERMANY, ARCHIVE_FRANCE,
                                             ARCHIVE_SPAIN,   ARCHIVE_EUROPE};
#endif
    int i;

    assert(sizeof(partition_info) == 0x2018);
    for (language = 0; language < LANGUAGE_COUNT; ++language) {
        table = archives[sets[language]];
        assert(localized_archives[language] == table);
#if defined(JGR_EU) || defined(JGR_JP)
        assert(!strcmp(table[PART_LOAD].name, loading[language]));
#else
        assert(!strcmp(table[PART_LOAD].name, "LOAD.AFS"));
#endif
#ifdef JGR_PAL50
        assert(!strcmp(table[PART_MISSIONSET].name, "MISSIONSET_P50.AFS"));
        assert(!strcmp(table[PART_PLAYDEMO].name, "PLAYDEMO_P50.AFS"));
#else
        assert(!strcmp(table[PART_MISSIONSET].name, "MISSIONSET.AFS"));
        assert(!strcmp(table[PART_PLAYDEMO].name, "PLAYDEMO.AFS"));
#endif
#ifdef JGR_JP
        assert(!strcmp(table[PART_TITLE].name, "TITLE.AFS"));
        assert(!strcmp(table[PART_GRF].name, "GRF.AFS"));
        assert(!strcmp(table[PART_DEMO26].name,
                       language ? "E_DEMO26.AFS" : "DEMO26.AFS"));
        assert(!strcmp(table[PART_DEMO30].name,
                       language ? "E_DEMO30.AFS" : "DEMO30.AFS"));
#endif
        next_id = loaded = offset = size = 0;
        for (i = 0; i < ARCHIVE_SLOTS; ++i) {
            list_slots[i] = (ArchiveSlot){1, {.bindings = &bindings[i]}, 1};
            batch_slots[i] = (ArchiveSlot){2, {.batches = &batches[i]}, 1};
        }
        load_partitions();
        assert(!size && next_partition() == PARTITION_COUNT);
        assert(loaded == 78);
#ifdef JGR_JP
        assert(offset == 4256);
#elif defined(JGR_EU)
        assert(offset == 4252);
#else
        assert(offset == 4248);
#endif
        for (i = 0; i < ARCHIVE_SLOTS; ++i) {
            assert(!list_slots[i].active && !batch_slots[i].active);
            assert(list_slots[i].group == 1 &&
                   list_slots[i].textures.bindings == &bindings[i]);
            assert(batch_slots[i].group == 2 &&
                   batch_slots[i].textures.batches == &batches[i]);
        }
    }
    return 0;
}
