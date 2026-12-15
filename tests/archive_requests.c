#include <assert.h>
#include <stdint.h>
#include "archives/read_list.h"
#include "task/transition_private.h"
#include "stages/textures.h"

unsigned char demo_buffer[0x400000], enemy_buffer[0x200000],
    option_buffer[0x100000];
unsigned char stage_buffer[1], game_buffer[1], tutorial_buffer[1];
unsigned char enemy_shared_buffer[1], player_effect_buffer[1];
unsigned char event_buffer[1], markedit_buffer[1], vmu_program[1];

/* every ArchiveSet but ARCHIVE_EUROPE_LIMITED and ARCHIVE_USA_LIMITED.
 * check_member requires each requested member in each of these sets. the
 * limited sets leave out many partitions, stage 2's and stage 3's among them */
static const int full_sets[] = {ARCHIVE_JAPAN,   ARCHIVE_EUROPE, ARCHIVE_USA,
                                ARCHIVE_GERMANY, ARCHIVE_FRANCE, ARCHIVE_SPAIN};
static const int counts[TRANSITION_END] = {
    [LOAD_LOGO] = 2,           [LOAD_TITLE] = 1,
    [LOAD_TITLE_LOGO] = 1,     [LOAD_GARAGE] = 1,
    [LOAD_MARK_EDITOR] = 1,    [LOAD_PLAYER] = 17,
    [LOAD_EFFECTS] = 1,        [LOAD_RIVAL] = 6,
    [LOAD_SECOND_PLAYER] = 10, [LOAD_PLAYER_SLOT0] = 10,
    [LOAD_PLAYER_SLOT1] = 10,  [LOAD_PLAYER_SLOT2] = 10,
    [LOAD_PLAYER_SLOT3] = 10,  [LOAD_ENEMY] = 23,
    [LOAD_STAGE] = 19,         [LOAD_DEMO] = 35,
    [LOAD_EVENT] = 87,         [LOAD_MISSION_DATA] = 53,
    [LOAD_MISSION_SET] = 64,   [LOAD_REPLAY] = PLAYDEMO_COUNT,
    [LOAD_STAGE1_AREA] = 4,    [LOAD_STAGE2_AREA] = 4,
    [LOAD_STAGE3_ZONE] = 2,    [LOAD_FONT_TEXTURE] = 128,
    [LOAD_FONT_JAPANESE] = 72, [LOAD_FONT_ENGLISH] = FONT3DE_COUNT,
    [LOAD_PROMO] = 2,          [LOAD_GRAFFITI] = 167,
    [LOAD_LOADING] = 1,        [LOAD_OPTIONS] = 1,
    [LOAD_OPTIONS_FONT] = 1,   [LOAD_SOUND] = 77,
    [LOAD_FONT_MAIN] = 1,      [LOAD_TUTORIAL] = 1,
};

/* capacity is a list's slot count, and initial the count it starts with.
 * used has a bit for each slot a batch fills. each stage's sets.h gives the
 * counts of its lists, and stage3_set_718 has its own. only
 * stage3_textures.set_235 and set_236 start short, with one entry in eight
 * slots */
typedef struct {
    TextureList *list;
    TextureName *names;
    unsigned capacity, initial, used;
} ListCoverage;

#define SET(id, capacity, count, init)                                         \
    {&stage1_textures.set_##id.list, stage1_textures.set_##id.names, capacity, \
     count, 0},
static ListCoverage coverage[] = {
#include "stages/shibuya/sets.h"
#undef SET
#define SET(id, capacity, count, init)                                         \
    {&stage2_textures.set_##id.list, stage2_textures.set_##id.names, capacity, \
     count, 0},
#include "stages/kogane/sets.h"
#undef SET
#define SET(id, capacity, count, init)                                         \
    {&stage3_textures.set_##id.list, stage3_textures.set_##id.names, capacity, \
     count, 0},
#include "stages/benten/sets.h"
    {&stage3_set_718, 0, 1, 1, 0},
#undef SET
};

static unsigned files, images, slots;
static TextureBatch *seen[PARTITION_COUNT][5];

static void check_batches(ArchiveRead *request)
{
    TextureBatch *batch = request->textures.batches;
    TextureRef *ref;
    unsigned i, count = sizeof(coverage) / sizeof(*coverage);
    uintptr_t previous = 0;

    assert(request->member < 5);
    if (seen[request->partition][request->member]) {
        assert(seen[request->partition][request->member] == batch);
        return;
    }
    seen[request->partition][request->member] = batch;
    ++files;
    for (; batch->refs; ++batch) {
        ++images;
        assert((uintptr_t)batch->image > previous);
        previous = (uintptr_t)batch->image;
        for (ref = batch->refs; ref->list; ++ref) {
            for (i = 0; i < count; ++i) {
                if (coverage[i].list == ref->list) {
                    break;
                }
            }
            assert(i < count && ref->number < coverage[i].capacity);
            assert(ref->list->textures &&
                   ref->list->count == coverage[i].initial);
            if (coverage[i].names) {
                assert(ref->list->textures == coverage[i].names);
            }
            coverage[i].used |= 1U << ref->number;
            ++slots;
        }
        assert(ref->number == (unsigned)-1);
    }
    assert(!batch->image);
}

static void check_coverage(void)
{
    unsigned i, capacity = 0, short_lists = 0;
    assert(files == 23 && images == 910 && slots == 5691);
    for (i = 0; i < sizeof(coverage) / sizeof(*coverage); ++i) {
        ListCoverage *set = &coverage[i];
        assert(set->capacity < 32 && set->used == (1U << set->capacity) - 1);
        if (set->initial != set->capacity) {
            assert(set->initial == 1 && set->capacity == 8);
            ++short_lists;
        }
        capacity += set->capacity;
    }
    assert(capacity == 5580 && short_lists == 2);
}

static TextureBinding *bindings[208];
static unsigned groups, lists, active_images;

static void check_texture_lists(ArchiveRead *request)
{
    TextureBinding *entry = request->textures.bindings;
    unsigned i;
    for (i = 0; i < groups; ++i) {
        if (entry == bindings[i]) {
            return;
        }
    }
    assert(groups < sizeof(bindings) / sizeof(*bindings));
    bindings[groups++] = entry;
    for (; entry->list; ++entry) {
        assert(entry->list->textures && entry->list->count && entry->images);
        ++lists;
        for (i = 0; i < entry->list->count; ++i) {
            uintptr_t image = (uintptr_t)entry->images[i];
            assert(image - (uintptr_t)demo_buffer < sizeof(demo_buffer) ||
                   image - (uintptr_t)enemy_buffer < sizeof(enemy_buffer) ||
                   image - (uintptr_t)option_buffer < sizeof(option_buffer));
            ++active_images;
        }
    }
    assert(!entry->images);
}

static void check_member(ArchiveRead *request)
{
    unsigned i;
    assert(request->partition >= 0 && request->partition < PARTITION_COUNT);
    assert(request->member >= 0);
    for (i = 0; i < sizeof(full_sets) / sizeof(*full_sets); ++i) {
        Partition *part = &archives[full_sets[i]][request->partition];
        assert(part->name && request->member < part->member_count);
    }
    if (request->mode == READ_TEXTURES) {
        assert(request->textures.bindings && request->group > 0);
    } else if (request->mode == READ_STAGE_TEXTURES) {
        assert(request->textures.batches && request->group > 0);
    } else {
        assert(!request->textures.bindings);
    }
    if (request->mode == READ_BANK || request->mode == READ_BANK_ALT) {
        assert(request->bank_type && request->partition == PART_E_SND_SE);
    } else {
        assert(!request->bank_type && !request->bank_slot);
    }
}

void check_loader(TransitionStep command, ArchiveRead *first);
void check_loader_recovery(void);

#ifdef JGR_JP
static void check_zako_sound(void)
{
    ArchiveRead *original = sound_loads[55];
    assert(original[0].member == 58 && original[0].mode == READ_BANK_ALT);
    assert(original[0].bank_type == SOSB && original[0].bank_slot == -1);
    assert(original[1].partition == PARTITION_COUNT);
    sound_loads[55] = 0;
    restore_zako_sound();
    assert(sound_loads[55] == original);
    assert(sound_loads[54]->member == 38 && sound_loads[56]->member == 60);
}
#endif

int main(void)
{
    Transition task = {0};
    TransitionStep step;
    int selections = 0, members = 0;
    int i, j;
    task.script = &step;
    for (i = 0; i < TRANSITION_END; ++i) {
        step.command = i;
        for (j = 0; j < counts[i]; ++j) {
            ArchiveRead *read;
            step.value = j;
            task.reads = 0;
            setup_transition(&task);
            assert(task.reads);
            ++selections;
            for (read = task.reads; read->partition != PARTITION_COUNT;
                 ++read) {
                assert(read - task.reads < 9);
                check_member(read);
                if (read->mode == READ_STAGE_TEXTURES) {
                    check_batches(read);
                }
                if (read->mode == READ_TEXTURES) {
                    check_texture_lists(read);
                }
                ++members;
            }
            if (i == LOAD_PLAYER || i == LOAD_SECOND_PLAYER ||
                i == LOAD_RIVAL ||
                (i >= LOAD_PLAYER_SLOT0 && i <= LOAD_PLAYER_SLOT3)) {
                static void *const destinations[] = {
                    PLAYER_SLOT_0, PLAYER_SLOT_1, PLAYER_SLOT_2, PLAYER_SLOT_3};
                unsigned slot = i == LOAD_PLAYER         ? 0
                                : i >= LOAD_PLAYER_SLOT0 ? i - LOAD_PLAYER_SLOT0
                                                         : 1;
                assert(task.reads[0].destination.bytes == destinations[slot]);
                assert(task.reads[0].mode == READ_PLAYER_TEXTURES);
                assert(task.reads[1].mode == READ_PLAYER);
                assert(task.reads[0].member == task.reads[1].member + 1);
                assert((uintptr_t)task.reads[0].destination.bytes + 0x1000 ==
                       (uintptr_t)task.reads[1].destination.bytes);
            }
            if (i == LOAD_FONT_TEXTURE) {
                FontTextureSet *set = letter_textures + j;
                assert(task.reads[0].textures.bindings == set->bindings);
                assert(set->bindings[0].list == &set->list &&
                       !set->bindings[1].list);
                assert(set->list.textures == set->names &&
                       set->list.count == 3);
                assert(set->images[2] == demo_buffer + 0x140);
            }
            check_loader(step, task.reads);
        }
    }
    check_coverage();
    check_loader_recovery();
    assert(replay_loads[PLAYDEMO_COUNT - 1]->member == PLAYDEMO_COUNT - 1);
    assert(sound_loads[68]->member == SND_SE_COUNT - 1);
    assert(font_english_loads[50]->member == 34);
#if defined(JGR_EU) || defined(JGR_JP)
    assert(font_english_loads[18]->member == 36);
    assert(font_english_loads[51]->member == 35);
    assert(stage3txp_all_00_textures[176].image == demo_buffer + 0x1a0240);
#else
    assert(font_english_loads[18]->member == 35);
    assert(font_english_loads[51]->member == 40);
    assert(stage3txp_all_00_textures[176].image == demo_buffer + 0x19fce0);
#endif
#ifdef JGR_JP
    check_zako_sound();
    assert(groups == 208 && lists == 2179 && active_images == 8937);
    assert(selections == 890 && members == 1194);
#elif defined(JGR_EU)
    assert(groups == 208 && lists == 2178 && active_images == 8936);
    assert(selections == 889 && members == 1193);
#else
    assert(groups == 208 && lists == 2178 && active_images == 8936);
    assert(selections == 888 && members == 1192);
#endif
    assert(player_loads[0] == player_loads[16] &&
           enemy_loads[1] == enemy_loads[4]);
    assert(archive_index[0] == logo_loads[0] && archive_index[7] == 0);
    step.command = TRANSITION_END;
    task.reads = title_loads[0];
    setup_transition(&task);
    assert(task.reads == title_loads[0]);
    step.command = -1;
    setup_transition(&task);
    assert(task.reads == title_loads[0]);
    return 0;
}
