#ifdef NONMATCHING
#include <shinobi.h>
#include <string.h>
#include "save/card.h"
#else
#include "save/card.h"
#include "task/pool.h"
void *memset(void *dst, int value, unsigned size);
int buInit(int capacity, int drives, void *work, void (*init)(void));
int buExit(void);
#endif

Card cards[CARD_DRIVES];
/* the backup library's work area, from start_cards to stop_cards */
void *card_work;

#ifdef NONMATCHING
static void copy_card_time(CardTime *dst, const BUS_TIME *src)
{
    dst->year = src->year;
    dst->month = src->month;
    dst->day = src->day;
    dst->hour = src->hour;
    dst->minute = src->minute;
    dst->second = src->second;
    dst->weekday = src->dayofweek;
}

int card_get_disk_info(int drive, DiskInfo *info)
{
    BUS_DISKINFO sdk;
    Sint32 rc = buGetDiskInfo(drive, &sdk);
    if (rc == BUD_ERR_OK && info) {
        memcpy(info->volume, sdk.volume, sizeof(info->volume));
        info->total_blocks = sdk.total_blocks;
        info->total_user_blocks = sdk.total_user_blocks;
        info->free_blocks = sdk.free_blocks;
        info->free_user_blocks = sdk.free_user_blocks;
        info->total_exec_blocks = sdk.total_exe_blocks;
        info->free_exec_blocks = sdk.free_exe_blocks;
        info->block_size = sdk.block_size;
        info->icon = sdk.icon_no;
        copy_card_time(&info->time, &sdk.time);
    }
    return (int)rc;
}

int card_get_file_info(int drive, const char *file, FileInfo *info)
{
    BUS_FILEINFO sdk;
    Sint32 rc = buGetFileInfo(drive, file, &sdk);
    if (rc == BUD_ERR_OK && info) {
        info->size = (unsigned)sdk.filesize;
        info->blocks = sdk.blocks;
        info->type = sdk.type;
        info->copy_flag = sdk.copyflag;
        info->header_offset = sdk.headerofs;
        copy_card_time(&info->time, &sdk.time);
    }
    return (int)rc;
}

int card_get_last_error(int drive)
{
    return (int)buGetLastError(drive);
}

int card_load_file(int drive, const char *file, void *data, unsigned blocks)
{
    return (int)buLoadFile(drive, file, data, (Uint32)blocks);
}

int card_is_ready(int drive)
{
    return (int)buIsReady(drive);
}

int card_stat(int drive)
{
    return (int)buStat(drive);
}

int card_find_file(int drive, const char *file)
{
    return (int)buIsExistFile(drive, file);
}

int card_get_file_size(int drive, const char *file)
{
    return (int)buGetFileSize(drive, file);
}

int card_get_disk_free(int drive, int type)
{
    return (int)buGetDiskFree(drive, type);
}

int card_find_exec_file(int drive, char *name)
{
    return (int)buFindExecFile(drive, name);
}

int card_defrag_disk(int drive, void *work)
{
    return (int)buDefragDisk(drive, work);
}

int card_set_file_attr(int drive, const char *file, unsigned short header,
                       unsigned char copy)
{
    return (int)buSetFileAttr(drive, file, (Uint16)header, (Uint8)copy);
}
#endif

/* buInit's capacity for 128 KB cards and its mask for all eight drives, the
 * SDK's BUD_CAPACITY_128KB and BUD_USE_DRIVE_ALL. BUM_WORK_SIZE(15, 8) is the
 * 61696 bytes of work area they need. WORK_BYTES gives 65536 */
enum { CAPACITY_128KB = 15, ALL_DRIVES = 255, WORK_BYTES = 65536 };

int start_cards(void)
{
    if (!card_work) {
        card_work = syMalloc(WORK_BYTES);
#ifdef NONMATCHING
        if (!card_work) {
            return -1;
        }
#endif
    }
    memset(cards, 0, sizeof(cards));
    return buInit(CAPACITY_128KB, ALL_DRIVES, card_work, setup_card_callbacks);
}

void stop_cards(void)
{
#ifdef NONMATCHING
    int busy;
    /* buDisableServer stops the library's server running at each Maple DMA's
     * end. stop_cards then runs it by hand until every drive is idle */
    buDisableServer();
    do {
        int d;
        busy = 0;
        for (d = 0; d < CARD_DRIVES; ++d) {
            if (buStat(d) != BUD_STAT_READY) {
                busy = 1;
            }
        }
        if (busy) {
            buExecServer();
        }
    } while (busy);
    card_reap_idle_buffers();
    if (buExit() == BUD_ERR_OK) {
        syFree(card_work);
        card_work = 0;
    }
#else
    /* buExit refuses with BUD_ERR_BUSY while a drive runs a command */
    while (buExit())
        ;
    syFree(card_work);
    card_work = 0;
#endif
}

Card *get_card(int drive)
{
    return &cards[drive];
}

int read_card(int drive, const char *file, void *data)
{
    return buLoadFile(drive, file, data, SYSTEM_BLOCKS);
}
