#ifdef NONMATCHING
#include <shinobi.h>
#include <string.h>
#include "save/card.h"
#else
#include "save/card.h"
#endif

/* the backup library's BUD_OP_MOUNT and BUD_OP_UNMOUNT. the library reports a
 * card's removal to card_complete as an UNMOUNT */
enum { MOUNT = 1, UNMOUNT = 2 };
/* the library's BUD_CBRET_OK. the library ignores what either callback
 * returns */
enum { CALLBACK_OK = 0 };

#ifdef NONMATCHING
enum { RETIRED_SLOTS = 16 };
/* the buffers card_retire_buffer keeps. completed is volatile because
 * card_complete sets it from the library's server, at a Maple DMA end */
static struct {
    int drive;
    void *buf;
    volatile unsigned char completed;
} retired_buffers[RETIRED_SLOTS];

void card_reap_idle_buffers(void)
{
    int i;
    for (i = 0; i < RETIRED_SLOTS; ++i) {
        void *ptr = retired_buffers[i].buf;
        if (ptr && (retired_buffers[i].completed ||
                    (unsigned)retired_buffers[i].drive >= CARD_DRIVES ||
                    buStat(retired_buffers[i].drive) == BUD_STAT_READY)) {
            retired_buffers[i].buf = 0;
            retired_buffers[i].drive = -1;
            retired_buffers[i].completed = 0;
            syFree(ptr);
        }
    }
}

int card_find_retirement_space(void)
{
    int i;
    card_reap_idle_buffers();
    for (i = 0; i < RETIRED_SLOTS; ++i) {
        if (!retired_buffers[i].buf) {
            return 1;
        }
    }
    return 0;
}

int card_retire_buffer(int drive, void *buf)
{
    int i;
    if (!buf) {
        return 1;
    }
    card_reap_idle_buffers();
    if ((unsigned)drive >= CARD_DRIVES || buStat(drive) == BUD_STAT_READY) {
        syFree(buf);
        return 1;
    }
    for (i = 0; i < RETIRED_SLOTS; ++i) {
        if (!retired_buffers[i].buf) {
            retired_buffers[i].completed = 0;
            retired_buffers[i].drive = drive;
            retired_buffers[i].buf = buf;
            if (buStat(drive) == BUD_STAT_READY) {
                retired_buffers[i].completed = 1;
                card_reap_idle_buffers();
            }
            return 1;
        }
    }
    return 0;
}

static void card_mark_drive_completed(int drive)
{
    int i;
    for (i = 0; i < RETIRED_SLOTS; ++i) {
        if (retired_buffers[i].buf && retired_buffers[i].drive == drive) {
            retired_buffers[i].completed = 1;
        }
    }
}
#else
void *memset(void *dst, int value, unsigned size);
void buSetCompleteCallback(int (*callback)(int, int, int, unsigned));
void buSetProgressCallback(int (*callback)(int, int, int, int));
#endif

#ifdef NONMATCHING
Sint32 card_complete(Sint32 drive, Sint32 op, Sint32 result, Uint32 param);
Sint32 card_progress(Sint32 drive, Sint32 op, Sint32 count, Sint32 total);
#else
int card_complete(int drive, int op, int result, unsigned param);
int card_progress(int drive, int op, int count, int total);
#endif

void setup_card_callbacks(void)
{
    buSetCompleteCallback(card_complete);
    buSetProgressCallback(card_progress);
}

#ifdef NONMATCHING
Sint32 card_complete(Sint32 drive, Sint32 op, Sint32 result, Uint32 param)
{
    Card *card;
    (void)param;
    if ((unsigned)drive >= CARD_DRIVES) {
        return CALLBACK_OK;
    }
    card_mark_drive_completed((int)drive);
    card = &cards[drive];
    switch (op) {
    case MOUNT:
        if (!result) {
            card->mounted = 1;
            if (!card_get_disk_info((int)drive, &card->disk)) {
                card->ready = 1;
            }
            card->result = 0;
        }
        break;
    case UNMOUNT:
        card->mounted = 0;
        card->ready = 0;
        card->count = 0;
        card->total = 0;
        card->operation = 0;
        memset(&card->disk, 0, sizeof(card->disk));
        break;
    default:
        card->result = (int)result;
        card_get_disk_info((int)drive, &card->disk);
        break;
    }
    card->operation = 0;
    return CALLBACK_OK;
}
#else
int card_complete(int drive, int op, int result, unsigned param)
{
    Card *card = &cards[drive];
    switch (op) {
    case MOUNT:
        if (!result) {
            card->mounted = 1;
            if (!buGetDiskInfo(drive, &card->disk)) {
                card->ready = 1;
            }
            card->result = 0;
        }
        break;
    case UNMOUNT:
        card->mounted = 0;
        card->ready = 0;
        card->count = 0;
        card->total = 0;
        card->operation = 0;
        memset(&card->disk, 0, sizeof(card->disk));
        break;
    default:
        card->result = result;
        buGetDiskInfo(drive, &card->disk);
        break;
    }
    card->operation = 0;
    return CALLBACK_OK;
}
#endif

#ifdef NONMATCHING
Sint32 card_progress(Sint32 drive, Sint32 op, Sint32 count, Sint32 total)
{
    Card *card;
    if ((unsigned)drive >= CARD_DRIVES) {
        return CALLBACK_OK;
    }
    card = &cards[drive];
#else
int card_progress(int drive, int op, int count, int total)
{
    Card *card = &cards[drive];
#endif
    card->count = count;
    card->total = total;
    card->operation = op;
    return CALLBACK_OK;
}
