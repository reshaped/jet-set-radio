#include "archives/buffers.h"
#include "archives/adxf.h"
#include "archives/gdrom.h"
#include "sound/effects.h"
#include "sound/driver.h"
#include "sound/music.h"
#include "sound/resources.h"
#include "sound/stream.h"
#include "task/transition_private.h"
#include "archives/read_list.h"
#include "player/player_assets.h"
#include "draw/texture_buffer.h"
#include "sound/sound.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif
#ifdef DREAMCAST
#include "crash.h"
#include "game.h"
#endif

void syCacheOCWB(void *data, unsigned bytes);
void syCacheOCBI(void *data, unsigned bytes);

int sdSysFlushHostCmd(void);
int sdSndSetFxPrg(signed char program, signed char output);

int njLoadTextureNum(unsigned number);
void njGarbageTexture(void *address, unsigned count);
unsigned njCalcTexture(unsigned mode);

#ifdef NONMATCHING
enum { MEMBER_RETRIES = 2 };

/* ADXF advances the file position even on a failed read. Reopen the same
 * member so the next attempt overwrites the buffer from its first sector. */
static void retry_member(Transition *task, int error)
{
    close_transition_member(task->slot);
    task->sectors_read = 0;
    if (task->slot->retries < MEMBER_RETRIES) {
        ++task->slot->retries;
        task->state = TRANSITION_OPEN;
        return;
    }

    release_transition(task);
#ifdef DREAMCAST
    unsigned partition = task->reads->partition;
    const char *name = partition < PARTITION_COUNT
                           ? localized_archives[language][partition].name
                           : 0;
    crash_archive(name ? name : "UNKNOWN ARCHIVE", error);
#else
    (void)error;
#endif
}

static void start_member(Transition *task, void *data)
{
    unsigned bytes = task->sectors * GD_SECTOR_BYTES;
    task->sectors_read = 0;
    syCacheOCWB(data, bytes);
    syCacheOCBI(data, bytes);
    int accepted = ADXF_ReadNw32(task->slot->handle, task->sectors, data);
    if (accepted != task->sectors) {
        retry_member(task, accepted < 0 ? accepted : ADXF_STAT_ERROR);
        return;
    }
    task->state = TRANSITION_POLL;
}

static void poll_member(Transition *task)
{
    ArchiveFile *file = task->slot->handle;
    int status = ADXF_GetStat(file);
    if (status != ADXF_STAT_READING && status != ADXF_STAT_READEND) {
        retry_member(task, status);
        return;
    }
    task->sectors_read = ADXF_GetNumReadSct(file);
    if (status == ADXF_STAT_READEND) {
        if (task->sectors_read == task->sectors) {
            task->state = TRANSITION_DISPATCH;
        } else {
            retry_member(task, ADXF_STAT_ERROR);
        }
    }
}
#else
#define READ_SECTORS(data)                                                     \
    do {                                                                       \
        syCacheOCWB(data, task->sectors * GD_SECTOR_BYTES);                    \
        syCacheOCBI(data, task->sectors * GD_SECTOR_BYTES);                    \
        ADXF_ReadNw32(task->slot->handle, task->sectors, data);                \
    } while (0)
#endif

/* a bank downloads as its member's size rounded up to whole BANK_ALIGN
 * bytes */
enum { BANK_ALIGN = 32 };
#define DOWNLOAD_BANK(index)                                                   \
    do {                                                                       \
        size = ((unsigned)ADXF_GetFsizeByte(task->slot->handle) +              \
                (BANK_ALIGN - 1)) /                                            \
               BANK_ALIGN * BANK_ALIGN;                                        \
        sound_result = sdMemBlkCreate(&task->block);                           \
        sound_result =                                                         \
            sdMemBlkSetPrm(task->block, buffer, size, SOUND_TRANSFER_SYNC, 0); \
        sound_result =                                                         \
            sdBankDownload(task->block, task->reads->bank_type, index);        \
        sound_result = sdSysFlushHostCmd();                                    \
    } while (0)

enum { MOST_LIST_TEXTURES = 100 };

/* point each name of task->group's list at its image, through an entry of
 * info. the port closes a read with a list of more than MOST_LIST_TEXTURES
 * textures */
/* @bug the original doesn't check a list's count, and a list of more than
 * MOST_LIST_TEXTURES textures overruns info */
#define BIND_TEXTURES(entry, offset)                                           \
    do {                                                                       \
        list = task->group->list;                                              \
        images = task->group->images;                                          \
        i = 0;                                                                 \
        entry = &info[i];                                                      \
        /* i * sizeof(TextureName), as a byte offset */                        \
        offset = ((i << 1) + (unsigned)i) * 4;                                 \
        for (; i < list->count; ++entry, offset += sizeof(TextureName), ++i) { \
            njSetTextureInfo(entry, *images, 0, 0, 0);                         \
            njSetTextureName((TextureName *)((char *)list->textures + offset), \
                             entry, 0, TEXTURE_MEMORY);                        \
            ++images;                                                          \
        }                                                                      \
    } while (0)

#define BIND_STAGE_TEXTURE()                                                   \
    do {                                                                       \
        number = ref->number;                                                  \
        list = ref->list;                                                      \
        njSetTextureInfo(info, *image, 0, 0, 0);                               \
        njSetTextureName(TEXTURE_AT(list->textures, number), info, 0, flags);  \
        njSetTexture(list);                                                    \
    } while (0)

/* with copy propagation off, CodeWarrior reads each local where the code
 * names it. it doesn't substitute the value last copied into the local */
#pragma opt_propagation off
void process_transition(Transition *task)
{
    void *buffer = option_buffer;
    TextureInfo info[MOST_LIST_TEXTURES];
    unsigned size, i;
    void **images;
    TextureInfo *entry;
    unsigned offset;
    TextureInfo *retry_entry;
    unsigned retry_offset;

    TextureList *list;
    TextureBatch *batch;
    void **image;
    unsigned number, flags;
    TextureRef *ref;

    ++task->ticks;
    switch (task->state) {
    case TRANSITION_RESET:
        transition_music_hook();
        task->state = TRANSITION_ACQUIRE;
        /* fall through */
    case TRANSITION_ACQUIRE:
        if (!acquire_transition(task)) {
            break;
        }
        /* fall through */
    case TRANSITION_OPEN:
        if (task->reads->partition == PARTITION_COUNT) {
            task->state = TRANSITION_DELETE;
            break;
        }
        task->slot->handle =
            ADXF_OpenAfs(task->reads->partition, task->reads->member);
        if (!task->slot->handle) {
#ifdef NONMATCHING
            retry_member(task, ADXF_STAT_ERROR);
#endif
            break;
        }
        /* on an empty member, the original stays in TRANSITION_OPEN and
         * opens the member again next update. the port closes it */
        if (!(task->sectors = ADXF_GetFsizeSct(task->slot->handle))) {
#ifdef NONMATCHING
            task->state = TRANSITION_CLOSE;
#endif
            break;
        }
#ifdef NONMATCHING
        if (task->sectors < 0) {
            retry_member(task, task->sectors);
            break;
        }
#endif
        task->state = TRANSITION_READ;
        break;
    case TRANSITION_READ:
        if (!stream_allows_read()) {
            break;
        }
#ifdef NONMATCHING
        if (task->reads->mode != READ_BANK &&
            task->reads->mode != READ_BANK_ALT) {
            buffer = task->reads->destination.bytes;
        }
        if (!buffer) {
            task->state = TRANSITION_CLOSE;
            break;
        }
        start_member(task, buffer);
#else
        if (task->reads->mode == READ_BANK ||
            task->reads->mode == READ_BANK_ALT) {
            READ_SECTORS(buffer);
        } else {
            READ_SECTORS(task->reads->destination.bytes);
        }
        task->state = TRANSITION_POLL;
#endif
        break;
    case TRANSITION_POLL:
#ifdef NONMATCHING
        poll_member(task);
#else
        switch (ADXF_GetStat(task->slot->handle)) {
        case ADXF_STAT_STOP:
        case ADXF_STAT_READING:
            task->sectors_read = ADXF_GetNumReadSct(task->slot->handle);
            break;
        case ADXF_STAT_READEND:
            task->sectors_read = ADXF_GetNumReadSct(task->slot->handle);
            task->state = TRANSITION_DISPATCH;
            break;
        }
#endif
        break;
    case TRANSITION_DISPATCH:
        if (task->override_bank) {
            if (!stream_allows_read()) {
                break;
            }
            DOWNLOAD_BANK(task->bank_slot);
            set_effect_slot(0, task->bank_slot, task->script->value);
            task->state = TRANSITION_BANK;
            break;
        }
        switch (task->reads->mode) {
        case READ_TEXTURES:
#ifdef NONMATCHING
        {
            int member_bytes = ADXF_GetFsizeByte(task->slot->handle);
            uintptr_t base = (uintptr_t)task->reads->destination.bytes;
            TextureBinding *g = task->reads->textures.bindings;
            int valid =
                (member_bytes > 0 && task->reads->destination.bytes != 0 &&
                 g != 0 && g->list != 0);
            while (valid && g->list) {
                unsigned k;
                if (g->list->count > sizeof(info) / sizeof(info[0]) ||
                    (g->list->count > 0 &&
                     (!g->images || !g->list->textures))) {
                    valid = 0;
                    break;
                }
                for (k = 0; k < g->list->count; ++k) {
                    uintptr_t addr = (uintptr_t)g->images[k];
                    if (addr < base ||
                        addr - base >= (uintptr_t)(unsigned)member_bytes) {
                        valid = 0;
                        break;
                    }
                }
                ++g;
            }
            if (!valid) {
                task->state = TRANSITION_CLOSE;
                break;
            }
        }
#endif
            task->group = task->reads->textures.bindings;
            task->groups = task->group;
            task->state = TRANSITION_TEXTURES;
            break;
        case READ_STAGE_TEXTURES:
            task->batch = task->reads->textures.batches;
            task->batches = task->batch;
            task->state = TRANSITION_STAGE_TEXTURES;
            break;
        case READ_BANK:
            if (!stream_allows_read()) {
                break;
            }
            DOWNLOAD_BANK(task->reads->bank_slot);
            if (task->reads->bank_type == SOSB) {
                set_effect_slot(0, task->reads->bank_slot, task->script->value);
            } else if (task->reads->bank_type == SMSB) {
                set_effect_slot(1, task->reads->bank_slot, task->script->value);
            }
            task->state = TRANSITION_BANK;
            break;
        case READ_BANK_ALT:
            if (!stream_allows_read()) {
                break;
            }
            DOWNLOAD_BANK(task->bank_slot);
            set_effect_slot(0, task->bank_slot, task->script->value);
            task->state = TRANSITION_BANK;
            break;
        case READ_PLAYER:
#ifdef NONMATCHING
            relocate_player(task->reads->destination.player,
                            ADXF_GetFsizeByte(task->slot->handle));
#else
            relocate_player(task->reads->destination.player);
#endif
            task->state = TRANSITION_CLOSE;
            break;
        case READ_PLAYER_TEXTURES:
            task->group = relocate_player_textures(
                task->reads->destination.player_textures);
            task->groups = task->group;
            task->state = TRANSITION_TEXTURES;
            break;
        case READ_EFFECT_TEXTURES:
            task->group = relocate_effect_textures();
            task->groups = task->group;
            task->state = TRANSITION_TEXTURES;
            break;
        default:
            task->state = TRANSITION_CLOSE;
            break;
        }
        break;
    case TRANSITION_TEXTURES:
#ifdef NONMATCHING
        if (!task->group) {
            task->state = TRANSITION_CLOSE;
            break;
        }
        {
            TextureBinding *g = task->group;
            while (g->list) {
                if (g->list->count > sizeof(info) / sizeof(info[0]) ||
                    (g->list->count > 0 &&
                     (!g->images || !g->list->textures))) {
                    task->state = TRANSITION_CLOSE;
                    break;
                }
                ++g;
            }
            if (task->state == TRANSITION_CLOSE) {
                break;
            }
        }
#endif
        /* while stream_allows_read refuses, the group waits for a later
         * update, which binds it again */
        while (task->group->list) {
            BIND_TEXTURES(entry, offset);
            if (!stream_allows_read()) {
                return;
            }
            if (njLoadTexture(list) < 0) {
                njGarbageTexture(texture_memory, TEXTURE_CAPACITY);
                BIND_TEXTURES(retry_entry, retry_offset);
                if (njLoadTexture(list) < 0) {
                    /* a load that fails again after njGarbageTexture is
                     * dropped. nothing reads the free texture memory that
                     * these two calls measure */
                    njCalcTexture(0);
                    njCalcTexture(1);
                }
            }
            ++task->group;
        }
        add_list_slot(task->groups, task->reads->group);
        task->state = TRANSITION_CLOSE;
        break;
    case TRANSITION_STAGE_TEXTURES:
        flags = TEXTURE_MEMORY;
        while ((ref = (batch = task->batch)->refs) != 0) {
            image = &batch->image;
            if (!stream_allows_read()) {
                return;
            }
            while (ref->list) {
                BIND_STAGE_TEXTURE();
                if (njLoadTextureNum(number) < 0) {
                    njGarbageTexture(texture_memory, TEXTURE_CAPACITY);
                    BIND_STAGE_TEXTURE();
                    if (njLoadTextureNum(number) < 0) {
                        njCalcTexture(0);
                        njCalcTexture(1);
                    }
                }
                ++ref;
            }
            ++task->batch;
        }
        add_batch_slot(task->batches, task->reads->group);
        task->state = TRANSITION_CLOSE;
        break;
    case TRANSITION_BANK:
        if (!sound_transfer_finished(&task->block)) {
            break;
        }
        if (task->reads->bank_type == SFOB) {
            do {
                sound_result = sdSndSetFxPrg(0, 0);
            } while (sound_result);
        }
        sound_result = sdMemBlkDestroy(task->block);
        task->state = TRANSITION_CLOSE;
        break;
    case TRANSITION_CLOSE:
#ifdef NONMATCHING
        close_transition_member(task->slot);
        task->slot->retries = 0;
#else
        /* @bug the slot keeps the closed handle, and release_transition closes
         * it again. if an open has taken its ADXF object by then, that close
         * frees the other's handle */
        ADXF_Close(task->slot->handle);
#endif
        ++task->reads;
        /* fall through */
    case TRANSITION_NEXT:
        if (task->reads->partition == PARTITION_COUNT) {
            ++task->script;
            ++task->index;
            if (task->script->command == TRANSITION_END) {
                task->state = TRANSITION_RELEASE;
                break;
            }
            setup_transition(task);
            task->state = TRANSITION_OPEN;
            break;
        }
        task->state = TRANSITION_OPEN;
        break;
    case TRANSITION_RELEASE:
        release_transition(task);
        /* fall through */
    case TRANSITION_DELETE:
        delete_task(&task->task);
        break;
    }
}
