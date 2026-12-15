#include "player/skater.h"
#include "task/stage.h"
#include "timing.h"
#include "menu/results.h"
#include "player/player.h"
#include "save/settings.h"

float floorf(float value);

#ifdef __MWERKS__

#define STAGE_META(field)                                                      \
    (*(unsigned char *)((char *)&game_settings.records[0][0].field + offset +  \
                        index))

static inline unsigned page_offset(unsigned page)
{
    unsigned start = page << 2;
    start += page;
    return start * sizeof(ScoreEntry);
}

#pragma opt_propagation off
#pragma opt_strength_reduction off

/* the image addresses four fields of a page's rows from four bases.
 * ScoreEntry's reserved byte gets no base, so it stays in its slot as the
 * rows move down */
#define SELECT_PAGE()                                                          \
    settings = &game_settings;                                                 \
    points = (char *)&settings->records[0][0].score + offset;                  \
    rank = (char *)&settings->records[0][0].rank + offset;                     \
    skater = (char *)&settings->records[0][0].skater + offset;                 \
    stage = (char *)&settings->records[0][0].stage + offset

#define SCORE(slot) (*(int *)(points + (slot) * sizeof(ScoreEntry)))
#define META(base, slot)                                                       \
    (*(unsigned char *)((base) + (slot) * sizeof(ScoreEntry)))

#define INSERT_RECORD(value)                                                   \
    i = 0;                                                                     \
    if (i < 5) {                                                               \
        int slot;                                                              \
        offset = page_offset(page);                                            \
        do {                                                                   \
            place = &results->place;                                           \
            slot = 4 - i;                                                      \
            if (*place == slot) {                                              \
                SELECT_PAGE();                                                 \
                SCORE(slot) = (value);                                         \
                META(rank, slot) = results->rank;                              \
                META(skater, slot) = player->character;                        \
                META(stage, slot) = results->stage;                            \
            } else if (*place < slot) {                                        \
                SELECT_PAGE();                                                 \
                SCORE(slot) = SCORE(3 - i);                                    \
                META(rank, slot) = META(rank, 3 - i);                          \
                META(skater, slot) = META(skater, 3 - i);                      \
                META(stage, slot) = META(stage, 3 - i);                        \
            } else {                                                           \
                break;                                                         \
            }                                                                  \
        } while (++i < 5);                                                     \
    }

void record_stage_score(StageResults *results, Player *player)
{
    char *points, *rank, *skater, *stage;
    int *place;
    unsigned offset;
    int i, page = stage_group();
    GameSettings *settings;
    int index, cursor;

    if (player->character > SKATER_POISON_JAM_ALT) {
        return;
    }

#ifdef JGR_SETTINGS_TEXTURE
    read_settings_texture();
#endif
    results->place = 5;
    switch (page) {
    case STAGE_SHIBUYA:
        index = get_stage_id() - PROGRESS_SHIBUYA_1;
        break;
    case STAGE_KOGANE:
        index = get_stage_id() - PROGRESS_KOGANE_1;
        break;
    case STAGE_BENTEN:
        index = get_stage_id() - PROGRESS_BENTEN_1;
        break;
    case STAGE_BANTAM:
        index = get_stage_id() - PROGRESS_BANTAM;
        page = 3;
        break;
    case STAGE_GRIND_SQUARE:
        index = get_stage_id() - PROGRESS_GRIND_SQUARE;
        page = 4;
        break;
    }

    switch (get_play_state()) {
    case PLAY_JET_GRAFFITI:
        page = page * RECORD_PAGES_PER_DISTRICT + RECORD_GRAFFITI;
        break;
    case PLAY_JET_TECHNIQUE:
        page = page * RECORD_PAGES_PER_DISTRICT + RECORD_TECHNIQUE;
        break;
    case PLAY_JET_CRUSH:
        page = page * RECORD_PAGES_PER_DISTRICT + RECORD_CRUSH;
        break;
    default: {
        int id = get_stage_id();
        if ((id >= PROGRESS_SHIBUYA_1 && id <= PROGRESS_BENTEN_5) ||
            id == PROGRESS_BANTAM || id == PROGRESS_GRIND_SQUARE) {
            int total;
            page *= RECORD_PAGES_PER_DISTRICT;
            total = results->total;
            index *= sizeof(ScoreEntry);
            offset = page_offset(page);
            points =
                (char *)(offset +
                         (unsigned long)&game_settings.records[0][0].score);
            if ((unsigned)total > *(unsigned *)(points + index)) {
                *(int *)((unsigned long)points + index) = total;
                STAGE_META(rank) = results->rank;
                STAGE_META(skater) = player->character;
                STAGE_META(stage) = results->stage;
            }
        }
#ifdef JGR_SETTINGS_TEXTURE
        write_settings_texture();
#endif
        return;
    }
    }

    i = 0;
    if (i < 5) {
        offset = page_offset(page);
        cursor = i;
        do {
            settings = &game_settings;
            points = (char *)&settings->records[0][0].score + offset;
            if ((unsigned)((volatile StageResults *)results)->total >
                *(unsigned *)(points + cursor)) {
                results->place = i;
                break;
            }
            cursor += sizeof(ScoreEntry);
        } while (++i < 5);
    }
    INSERT_RECORD(results->total)
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
}

void record_stage_time(StageResults *results, Player *player)
{
    char *points, *rank, *skater, *stage;
    int *place;
    GameSettings *settings;
    int cursor;
    unsigned offset;
    int i, page = stage_group();
    int time;

    if (player->character > SKATER_POISON_JAM_ALT) {
        return;
    }

#ifdef JGR_SETTINGS_TEXTURE
    read_settings_texture();
#endif
    results->place = 5;
    /* round the ticks to the hundredths of a second a page saves */
    time =
        floorf(results->total / (float)GAME_TICKS_PER_SECOND * 100.0F + 0.5F);
    switch (page) {
    case STAGE_BANTAM:
        page = 3;
        break;
    case STAGE_GRIND_SQUARE:
        page = 4;
        break;
    }
    page = page * RECORD_PAGES_PER_DISTRICT + RECORD_CRUSH;

    i = 0;
    if (i < 5) {
        offset = page_offset(page);
        cursor = i;
        do {
            settings = &game_settings;
            points = (char *)&settings->records[0][0].score + offset;
            if (!*(int *)(points + cursor) ||
                *(int *)(points + cursor) > time) {
                results->place = i;
                break;
            }
            cursor += sizeof(ScoreEntry);
        } while (++i < 5);
    }
    INSERT_RECORD(time)
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
}

#else

/* the RECORD_STORY page of the stage's district, or -1 for none. STAGE_FINAL
 * has no district, so each later group's district is the group less one.
 * story_page also sets results->place to RECORDS_PER_PAGE, no place, unless
 * the character is past SKATER_POISON_JAM_ALT */
static int story_page(StageResults *results, Player *player)
{
    int group = stage_group();
    if ((unsigned)player->character > SKATER_POISON_JAM_ALT) {
        return -1;
    }
    results->place = RECORDS_PER_PAGE;
    if ((unsigned)group > STAGE_GRIND_SQUARE || group == STAGE_FINAL) {
        return -1;
    }
    return (group > STAGE_FINAL ? group - 1 : group) *
           RECORD_PAGES_PER_DISTRICT;
}

static void set_record(ScoreEntry *entry, StageResults *results, Player *player,
                       int value)
{
    entry->score = value;
    entry->rank = results->rank;
    entry->skater = player->character;
    entry->stage = results->stage;
}

static void insert_record(StageResults *results, Player *player, int page,
                          int value, int timed)
{
    ScoreEntry *entries = game_settings.records[page];
    int i, j;
    for (i = 0; i < RECORDS_PER_PAGE; ++i) {
        int current = entries[i].score;
        if (timed ? current && current <= value
                  : (unsigned)current >= (unsigned)value) {
            continue;
        }
        /* ScoreEntry's reserved byte stays in its slot as the rows move
         * down */
        for (j = RECORDS_PER_PAGE - 1; j > i; --j) {
            unsigned char reserved = entries[j].reserved;
            entries[j] = entries[j - 1];
            entries[j].reserved = reserved;
        }
        set_record(&entries[i], results, player, value);
        results->place = i;
        break;
    }
}

void record_stage_score(StageResults *results, Player *player)
{
    static const int first[] = {PROGRESS_SHIBUYA_1, PROGRESS_KOGANE_1,
                                PROGRESS_BENTEN_1, PROGRESS_BANTAM,
                                PROGRESS_GRIND_SQUARE};
    static const int last[] = {PROGRESS_SHIBUYA_4, PROGRESS_KOGANE_4,
                               PROGRESS_BENTEN_5, PROGRESS_BANTAM,
                               PROGRESS_GRIND_SQUARE};
    int page = story_page(results, player);

    if (page < 0) {
        return;
    }
    switch (get_play_state()) {
    case PLAY_JET_GRAFFITI:
        page += RECORD_GRAFFITI;
        break;
    case PLAY_JET_TECHNIQUE:
        page += RECORD_TECHNIQUE;
        break;
    case PLAY_JET_CRUSH:
        page += RECORD_CRUSH;
        break;
    default: {
        int id = get_stage_id();
        int group = RECORD_DISTRICT(page);
        ScoreEntry *entry;
        if (id < first[group] || id > last[group]) {
            return;
        }
        entry = &game_settings.records[page][id - first[group]];
        if ((unsigned)results->total > (unsigned)entry->score) {
            set_record(entry, results, player, results->total);
        }
        return;
    }
    }
    insert_record(results, player, page, results->total, 0);
}

void record_stage_time(StageResults *results, Player *player)
{
    int page = story_page(results, player);
    float hundredths =
        results->total / (float)GAME_TICKS_PER_SECOND * 100.0F + 0.5F;

    /* 0 marks an empty slot, so a saved time must be positive. it must also
     * fit an int */
    if (page < 0 || results->total <= 0 || hundredths >= 2147483648.0F) {
        return;
    }
    insert_record(results, player, page + RECORD_CRUSH, (int)hundredths, 1);
}
#endif
