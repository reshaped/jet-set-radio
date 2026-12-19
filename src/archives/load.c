#include "archives/adxf.h"
#include "archives.h"
#include "game.h"
#include "text/text.h"
#ifdef DREAMCAST
#include "crash.h"
#endif

#if defined(JGR_EU) || defined(JGR_JP)
#define ENGLISH_ARCHIVES ARCHIVE_EUROPE
#else
#define ENGLISH_ARCHIVES ARCHIVE_USA
#endif
Partition *localized_archives[LANGUAGE_COUNT] = {
    archives[ARCHIVE_JAPAN],   archives[ENGLISH_ARCHIVES],
    archives[ARCHIVE_GERMANY], archives[ARCHIVE_FRANCE],
    archives[ARCHIVE_SPAIN],   archives[ARCHIVE_EUROPE]};

unsigned partition_info[PARTITION_INFO_WORDS];

void load_partitions(void)
{
    long i;
    int byte_offset = 0;

    for (i = 0; i < PARTITION_COUNT; ++i) {
        if (localized_archives[language][i].member_count) {
#ifdef DREAMCAST
            Partition *entry = &localized_archives[language][i];
            int error = ADXF_LoadPartition(
                i, entry->name, (unsigned char *)partition_info + byte_offset,
                entry->member_count);
            if (error < 0) {
                crash_archive(entry->name, error);
            }
#else
            ADXF_LoadPartition(i, localized_archives[language][i].name,
                               (unsigned char *)partition_info + byte_offset,
                               localized_archives[language][i].member_count);
#endif
            byte_offset += ADXF_GetPtinfoSize(i);
        }
    }

    for (i = 0; i < (int)ARCHIVE_SLOTS; ++i) {
        list_slots[i].active = 0;
        batch_slots[i].active = 0;
    }
}
