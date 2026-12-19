/* these stubs stand in for the disc, texture memory, sound driver and
 * relocators under process_transition. each asserts the call it receives. a
 * read gains a sector at each poll, and its third poll reports its end. a
 * bank's transfer finishes at its second status check. sdSndSetFxPrg fails
 * every other call, so each SFOB bank takes two. tests/archive_requests.c
 * runs check_loader on every row of every load table */
#include <assert.h>
#include <string.h>
#include "archives/read_list.h"
#include "player/player_assets.h"
#include "task/transition_private.h"
#include "sound/stream.h"
#include "sound/driver.h"
#include "draw/texture_buffer.h"
#include "archives/gdrom.h"
#ifdef DREAMCAST
#include "crash.h"
#include "game.h"
#include <setjmp.h>
#endif

extern unsigned char option_buffer[];
int sound_result;
static Transition task;
static SoundDriver driver;
static StreamPort music;
static struct _adx_talk {
    int status;
} decoder = {ADX_HEADER_READY};
static struct SDS_MEMBLK {
    ArchiveRead *read;
} sound_block;
static EffectsTask effects;
static ArchiveRead *pending;
struct adxf_obj {
    ArchiveRead *read;
};
static ArchiveFile opened;
static int safe, poll, closes, reads, cache_ops, transfer, fx_calls,
    music_hooks;
static int failures, garbage, measures, uploads, stall_after;
static int player_relocations;
static TextureList *selected;
static TextureName *bound;
static void *pixels;
static unsigned next_name;
static TextureBinding empty[1];

/* each member the stubs open is 4097 bytes in 3 sectors. a read moves the
 * whole sectors. a bank's transfer rounds the bytes up to a multiple of 32 */
#define MEMBER_SECTORS 3
#define MEMBER_BYTES 4097
#define READ_BYTES (MEMBER_SECTORS * GD_SECTOR_BYTES)
#define BANK_BYTES 4128

static int reject_open, accepted = MEMBER_SECTORS;
static int second_poll = ADXF_STAT_READING;

Task *find_task(int id)
{
    if (id == TASK_LOADING) {
        return 0;
    }
    if (id == EFFECTS_TASK) {
        return &effects.task;
    }
    assert(id == SOUND_DRIVER_TASK);
    return &driver.task;
}

void delete_task(Task *base)
{
    assert(base == &task.task);
    base->flags |= TASK_DELETE;
}

void njMemCopy(void *dst, const void *src, int length)
{
    memcpy(dst, src, length);
}
void transition_music_hook(void)
{
    ++music_hooks;
}
int ADXT_GetStat(ADXT handle)
{
    assert(handle == &decoder);
    return handle->status;
}
int ADXT_IsIbufSafety(ADXT handle)
{
    assert(handle == &decoder);
    return safe;
}

ArchiveFile *ADXF_OpenAfs(int partition, int member)
{
    assert(task.reads == pending && partition == pending->partition &&
           member == pending->member);
#ifdef NONMATCHING
    assert(!task.slot->handle && !opened.read);
#endif
    if (reject_open) {
        return 0;
    }
    opened.read = pending;
    return &opened;
}

int ADXF_GetFsizeSct(ArchiveFile *file)
{
    assert(file == &opened && file->read == pending);
    return MEMBER_SECTORS;
}
int ADXF_GetFsizeByte(ArchiveFile *file)
{
    assert(file == &opened && file->read == pending);
    return MEMBER_BYTES;
}

static void *destination(void)
{
    if (pending->mode == READ_BANK || pending->mode == READ_BANK_ALT) {
        return option_buffer;
    }
    return pending->destination.bytes;
}

void syCacheOCWB(void *data, unsigned bytes)
{
    assert(data == destination() && bytes == READ_BYTES && !cache_ops);
    cache_ops = 1;
}

void syCacheOCBI(void *data, unsigned bytes)
{
    assert(data == destination() && bytes == READ_BYTES && cache_ops == 1);
    cache_ops = 2;
}

int ADXF_ReadNw32(ArchiveFile *file, int sectors, void *data)
{
    assert(file == &opened && file->read == pending &&
           sectors == MEMBER_SECTORS && data == destination() &&
           cache_ops == 2);
    ++reads;
    cache_ops = 0;
    poll = 0;
    return accepted;
}

int ADXF_GetStat(ArchiveFile *file)
{
    assert(file == &opened && file->read == pending);
    assert(accepted == MEMBER_SECTORS);
    if (++poll == 2) {
        return second_poll;
    }
#ifndef NONMATCHING
    if (poll == 1) {
        return ADXF_STAT_STOP;
    }
#endif
    return poll == MEMBER_SECTORS ? ADXF_STAT_READEND : ADXF_STAT_READING;
}
int ADXF_GetNumReadSct(ArchiveFile *file)
{
    assert(file == &opened && file->read == pending);
    return poll;
}
void ADXF_Close(ArchiveFile *file)
{
    assert(file == task.slot->handle);
#ifdef NONMATCHING
    assert(file == &opened && file->read == pending);
    file->read = 0;
#else
    if (task.state == TRANSITION_CLOSE) {
        assert(file == &opened && file->read == pending);
    }
#endif
    ++closes;
}

#ifdef NONMATCHING
void relocate_player(PlayerFile *file, int bytes)
{
    assert(bytes == MEMBER_BYTES);
#else
void relocate_player(PlayerFile *file)
{
#endif
    assert(pending->mode == READ_PLAYER && file == pending->destination.player);
    ++player_relocations;
}

TextureResource *relocate_player_textures(PlayerTextureFile *file)
{
    assert(pending->mode == READ_PLAYER_TEXTURES &&
           file == pending->destination.player_textures);
    return empty;
}

TextureResource *relocate_effect_textures(void)
{
    assert(pending->mode == READ_EFFECT_TEXTURES);
    return empty;
}

void njSetTextureInfo(TextureInfo *info, unsigned short *src, int type,
                      int width, int height)
{
    assert(!type && !width && !height);
#ifdef NONMATCHING
    info->texaddr = src;
#else
    info->pixels = src;
#endif
}

void njSetTextureName(TextureName *name, void *address, unsigned index,
                      unsigned attributes)
{
    TextureInfo *info = address;
    assert(!index && attributes == TEXTURE_MEMORY);
    bound = name;
    pixels = TEXINFO_PIXELS(info);
    if (task.state == TRANSITION_TEXTURES) {
        TextureBinding *group = task.group;
        assert(next_name < group->list->count && group->list->count <= 100);
        assert(bound == &group->list->textures[next_name]);
        assert(pixels == group->images[next_name]);
        ++next_name;
    }
}

int njSetTexture(TextureList *list)
{
    selected = list;
    return 1;
}

static int upload(void)
{
    if (failures) {
        --failures;
        return -1;
    }
    if (++uploads == stall_after) {
        safe = 0;
    }
    return 1;
}

int njLoadTexture(TextureList *list)
{
    assert(list == task.group->list && next_name == list->count);
    next_name = 0;
    return upload();
}

int njLoadTextureNum(unsigned number)
{
    assert(selected && bound == &selected->textures[number] &&
           pixels == task.batch->image);
    return upload();
}

void njGarbageTexture(void *address, unsigned count)
{
    assert(address == texture_memory && count == TEXTURE_CAPACITY);
    ++garbage;
}

unsigned njCalcTexture(unsigned mode)
{
    assert(mode == (unsigned)(measures % 2));
    ++measures;
    return 0;
}

int sdMemBlkCreate(SDMEMBLK *block)
{
    assert(!transfer);
    sound_block.read = pending;
    *block = &sound_block;
    transfer = 1;
    return 0;
}

int sdMemBlkSetPrm(SDMEMBLK block, const void *data, int size,
                   SoundTransferCallback callback, const void *arg)
{
    assert(block->read == pending && data == option_buffer &&
           size == BANK_BYTES);
    assert(callback == SOUND_TRANSFER_SYNC && !arg && transfer == 1);
    transfer = 2;
    return 0;
}

int sdBankDownload(SDMEMBLK block, unsigned bank, signed char slot)
{
    assert(block->read == pending && bank == pending->bank_type &&
           transfer == 2);
    assert(slot == (task.override_bank || pending->mode == READ_BANK_ALT
                        ? task.bank_slot
                        : pending->bank_slot));
    transfer = 3;
    return 0;
}

int sdSysFlushHostCmd(void)
{
    assert(transfer == 3);
    transfer = 4;
    return 0;
}
int sdMemBlkGetStat(SDMEMBLK block, unsigned *stat)
{
    assert(block->read == pending && transfer >= 4);
    *stat = transfer++ == 4 ? 0 : 1;
    return 0;
}

int sdSndSetFxPrg(signed char program, signed char output)
{
    assert(!program && !output && pending->bank_type == SFOB);
    return ++fx_calls % 2;
}

int sdMemBlkDestroy(SDMEMBLK block)
{
    assert(block->read == pending && transfer == 6);
    transfer = 0;
    return 0;
}

static void tick(unsigned state)
{
    int ticks = task.ticks;
    process_transition(&task);
    assert(task.state == state && task.ticks == ticks + 1);
}

static void start(TransitionStep *script)
{
    music.handle = &decoder;
    driver.music_port = &music;
    task = (Transition){0};
    transition_init(&task.task, script);
    assert(task.slot && task.state == TRANSITION_OPEN);
    safe = 1;
    closes = reads = 0;
}

static void read_member(void)
{
    tick(TRANSITION_READ);
    safe = 0;
    tick(TRANSITION_READ);
    safe = 1;
    tick(TRANSITION_POLL);
    tick(TRANSITION_POLL);
    assert(task.sectors_read == 1);
    tick(TRANSITION_POLL);
    assert(task.sectors_read == 2);
    tick(TRANSITION_DISPATCH);
    assert(task.sectors_read == task.sectors);
}

#ifdef NONMATCHING
int display_enabled;
unsigned char option_buffer[READ_BYTES];
static unsigned char data[READ_BYTES];
static ArchiveRead requests[] = {
    ARCHIVE_MEMBER(PLAYER, 0, data, 0, 0, READ_PLAYER, 0, 0),
    DATA(PLAYER, 1, data), END_LIST};
static TransitionStep script[] = {{LOAD_PLAYER, 0}, {TRANSITION_END, 0}};

void setup_transition(Transition *transition)
{
    transition->reads = pending = requests;
}

#ifdef DREAMCAST
int language = LANGUAGE_ENGLISH;
Partition *localized_archives[] = {0, archives[ARCHIVE_USA]};
static jmp_buf archive_error;
static int last_error;

_Noreturn void crash_archive(const char *name, int error)
{
    assert(name == archives[ARCHIVE_USA][PART_PLAYER].name);
    last_error = error;
    longjmp(archive_error, 1);
}
#endif

/* Reopen the member after a failed start or a partial read that stalls. Wait
 * for the next loading screen update before retrying. */
static void retry(void)
{
    int before = reads;
    transition_update(&task.task);
    assert(task.state == TRANSITION_OPEN && task.reads == pending);
    assert(!task.sectors_read && !task.slot->handle && !opened.read);
    assert(reads == before + !reject_open && closes == reads);
}

static void permanent_failure(int error)
{
    start(script);
    retry();
    retry();
#ifdef DREAMCAST
    if (!setjmp(archive_error)) {
        transition_update(&task.task);
        assert(0);
    }
    assert(last_error == error);
#else
    (void)error;
    transition_update(&task.task);
    assert(task.task.flags & TASK_DELETE);
#endif
    assert(!task.slot && !opened.read && task.reads == requests);
    assert(reads == (reject_open ? 0 : 3) && closes == reads);
    transition_destroy(&task.task);
    assert(closes == reads);
}

int main(void)
{
    start(script);
    reject_open = 1;
    retry();
    reject_open = 0;
    second_poll = ADXF_STAT_ERROR;
    retry();
    second_poll = ADXF_STAT_READING;
    read_member();
    tick(TRANSITION_CLOSE);
    assert(player_relocations == 1);
    tick(TRANSITION_OPEN);
    ++pending;

    /* Each member gets its own retry budget. */
    accepted = 0;
    retry();
    accepted = MEMBER_SECTORS - 1;
    retry();
    accepted = MEMBER_SECTORS;
    read_member();
    tick(TRANSITION_CLOSE);
    tick(TRANSITION_RELEASE);
    tick(TRANSITION_DELETE);
    assert(!task.slot && reads == 5 && closes == reads);

    reject_open = 1;
    permanent_failure(ADXF_STAT_ERROR);
    reject_open = 0;
    accepted = -3;
    permanent_failure(-3);
    accepted = MEMBER_SECTORS;
    second_poll = ADXF_STAT_ERROR;
    permanent_failure(ADXF_STAT_ERROR);
    second_poll = ADXF_STAT_STOP;
    permanent_failure(ADXF_STAT_STOP);
    second_poll = ADXF_STAT_READEND;
    permanent_failure(ADXF_STAT_ERROR);
    assert(player_relocations == 1);
    return 0;
}
#else
static void load_bank(void)
{
    int slot = task.override_bank || pending->mode == READ_BANK_ALT
                   ? task.bank_slot
                   : pending->bank_slot;
    int before = fx_calls;
    memset(&effects, -1, sizeof(effects));
    safe = 0;
    tick(TRANSITION_DISPATCH);
    assert(!transfer);
    safe = 1;
    tick(TRANSITION_BANK);
    if (pending->bank_type == SOSB) {
        assert(effects.shot_banks[slot] == task.script->value);
    }
    if (pending->bank_type == SMSB) {
        assert(effects.midi_banks[slot] == task.script->value);
    }
    tick(TRANSITION_BANK);
    tick(TRANSITION_CLOSE);
    assert(!transfer &&
           fx_calls == before + (pending->bank_type == SFOB ? 2 : 0));
}

void check_loader(TransitionStep command, ArchiveRead *first)
{
    TransitionStep script[] = {command, {TRANSITION_END, 0}};
    start(script);
    for (pending = first; pending->partition != PARTITION_COUNT; ++pending) {
        read_member();
        switch (pending->mode) {
        case READ_BANK:
        case READ_BANK_ALT:
            load_bank();
            break;
        case READ_PLAYER: {
            int before = player_relocations;
            tick(TRANSITION_CLOSE);
            assert(player_relocations == before + 1);
            break;
        }
        case READ_TEXTURES:
        case READ_PLAYER_TEXTURES:
        case READ_EFFECT_TEXTURES:
            tick(TRANSITION_TEXTURES);
            tick(TRANSITION_CLOSE);
            assert(list_slots[0].active &&
                   list_slots[0].textures.bindings == task.groups);
            assert(list_slots[0].group == (unsigned)pending->group);
            list_slots[0].active = 0;
            break;
        case READ_STAGE_TEXTURES:
            tick(TRANSITION_STAGE_TEXTURES);
            tick(TRANSITION_CLOSE);
            assert(batch_slots[0].active && batch_slots[0].textures.batches ==
                                                pending->textures.batches);
            assert(batch_slots[0].group == (unsigned)pending->group);
            batch_slots[0].active = 0;
            break;
        default:
            tick(TRANSITION_CLOSE);
        }
        tick(pending[1].partition == PARTITION_COUNT ? TRANSITION_RELEASE
                                                     : TRANSITION_OPEN);
    }
    assert(reads == pending - first && closes == reads);
    if (!reads) {
        tick(TRANSITION_DELETE);
        tick(TRANSITION_DELETE);
        transition_destroy(&task.task);
    } else {
        tick(TRANSITION_DELETE);
        assert(task.index == 2 && task.script == task.steps + 1);
    }
    assert(!task.slot && (task.task.flags & TASK_DELETE) &&
           closes == reads + 1);
}

void check_loader_recovery(void)
{
    TextureName names[2];
    TextureList lists[2] = {{names, 1}, {names + 1, 1}};
    void *images[] = {names, names + 1};
    TextureBinding groups[] = {{lists, images}, {lists + 1, images + 1}, {0}};
    TextureRef refs[] = {{lists, 0}, {0}, {lists + 1, 0}, {0}};
    TextureBatch batches[] = {{refs, names}, {refs + 2, names + 1}, {0}};
    ArchiveRead requests[] = {TEXTURES(GAME, 0, names, groups, 1),
                              STAGE_TEXTURES(STAGE1, 0, names, batches, 2),
                              END_LIST};
    TransitionStep script[] = {
        {LOAD_SOUND, 0}, {LOAD_SOUND, 1}, {TRANSITION_END, 0}};

    start(script);
    /* requests stands in for the first command's reads */
    pending = task.reads = requests;
    read_member();
    tick(TRANSITION_TEXTURES);
    /* the first group's upload fails once, and its retry succeeds. stall_after
     * is 1, so from then on the stub's ADXT_IsIbufSafety reports the stream's
     * buffer unsafe. stream_allows_read refuses the second group */
    uploads = garbage = measures = 0;
    stall_after = failures = 1;
    tick(TRANSITION_TEXTURES);
    assert(task.group == groups + 1 && garbage == 1 && !measures &&
           uploads == 1);
    /* the tick set the second group's texture names, then returned when
     * stream_allows_read refused. the next tick sets them again. both of the
     * group's uploads fail, so the loader calls njCalcTexture(0) and
     * njCalcTexture(1) */
    assert(next_name == lists[1].count);
    next_name = 0;
    safe = 1;
    failures = 2;
    tick(TRANSITION_CLOSE);
    assert(uploads == 1 && garbage == 2 && measures == 2 && !failures);
    assert(list_slots[0].textures.bindings == groups);
    list_slots[0].active = 0;

    /* the stage texture batches repeat the failed uploads and the refusal */
    tick(TRANSITION_OPEN);
    ++pending;
    read_member();
    tick(TRANSITION_STAGE_TEXTURES);
    stall_after = 2;
    failures = 1;
    tick(TRANSITION_STAGE_TEXTURES);
    assert(task.batch == batches + 1 && garbage == 3 && measures == 2 &&
           uploads == 2);
    safe = 1;
    failures = 2;
    tick(TRANSITION_CLOSE);
    assert(uploads == 2 && garbage == 4 && measures == 4 && !failures);
    assert(batch_slots[0].textures.batches == batches);
    batch_slots[0].active = 0;
    stall_after = 0;

    /* closing the last request starts the script's second command. with
     * override_bank set, its bank goes to bank_slot rather than the read's
     * own slot */
    tick(TRANSITION_OPEN);
    assert(task.index == 2 && task.reads == sound_loads[1]);
    pending = task.reads;
    task.override_bank = 1;
    task.bank_slot = 5;
    read_member();
    load_bank();
    assert(effects.shot_banks[5] == 1 && effects.shot_banks[1] == -1);
    tick(TRANSITION_RELEASE);
    tick(TRANSITION_DELETE);
    assert(reads == 3 && closes == 4);

    /* a zeroed task is at TRANSITION_RESET and holds no transition slot. one
     * tick runs the music hook, acquires a slot and opens the first read */
    task = (Transition){0};
    task.reads = pending = sound_loads[0];
    tick(TRANSITION_READ);
    assert(music_hooks == 1 && task.slot);
    transition_destroy(&task.task);
}
#endif
