#include <assert.h>
#include <limits.h>
#include "graffiti/graffiti.h"
#include "hud/trick_display.h"
#include <string.h>
#include "player/player.h"
#include "save/settings.h"
#include "menu/results.h"

GameSettings game_settings;
static int group, stage, mode;
static Player player;

/* TIME_31 and TIME_32 are 31 and 32 ticks as record_stage_time saves them, in
 * hundredths of a second */
#ifdef JGR_PAL50
#define TIME_31 124
#define TIME_32 128
#else
#define TIME_31 103
#define TIME_32 107
#endif

int stage_group(void)
{
    return group;
}
int get_stage_id(void)
{
    return stage;
}
int get_play_state(void)
{
    return mode;
}

static void check_entry(ScoreEntry *entry, int score, int rank, int skater,
                        int id)
{
    assert(entry->score == score);
    assert(entry->rank == rank);
    assert(entry->skater == skater);
    assert(entry->stage == id);
}

static void stage_records(void)
{
    /* each row gives a group and a stage ID, then the page and slot of their
     * story score */
    static const int cases[][4] = {{0, 1, 0, 0},   {0, 4, 0, 3},  {1, 5, 4, 0},
                                   {1, 8, 4, 3},   {2, 9, 8, 0},  {2, 13, 8, 4},
                                   {4, 22, 12, 0}, {5, 27, 16, 0}};
    GameSettings before;
    StageResults r = {.total = 500, .rank = 4};
    unsigned i;

    mode = PLAY_STORY;
    for (i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        ScoreEntry *entry = &game_settings.records[cases[i][2]][cases[i][3]];
        group = cases[i][0];
        stage = cases[i][1];
        r.stage = stage + 40;
        player.character = 15;
        record_stage_score(&r, &player);
        assert(r.place == 5);
        check_entry(entry, 500, 4, 15, r.stage);
        player.character = 2;
        record_stage_score(&r, &player);
        check_entry(entry, 500, 4, 15, r.stage);
    }

    before = game_settings;
    stage = 28;
    r.total = 1000;
    record_stage_score(&r, &player);
    assert(!memcmp(&before, &game_settings, sizeof before));
}

static void score_tables(void)
{
    /* group 2 keeps these modes' records on pages 9, 10 and 11 */
    static const int modes[] = {PLAY_JET_CRUSH, PLAY_JET_TECHNIQUE,
                                PLAY_JET_GRAFFITI};
    StageResults r = {.stage = 12, .rank = 4};
    unsigned i, j;

    group = 2;
    stage = 12;
    player.character = 3;
    for (i = 0; i < 3; ++i) {
        ScoreEntry *scores = game_settings.records[9 + i];
        mode = modes[i];
        for (j = 0; j < 5; ++j) {
            scores[j] =
                (ScoreEntry){500 - 100 * (int)j, j, j + 1, j + 2, j + 3};
        }

        /* a new score equal to a kept one goes below it. each slot keeps its
         * reserved byte as the records move down */
        r.total = 400;
        record_stage_score(&r, &player);
        assert(r.place == 2);
        check_entry(&scores[1], 400, 1, 2, 3);
        check_entry(&scores[2], 400, 4, 3, 12);
        check_entry(&scores[3], 300, 2, 3, 4);
        check_entry(&scores[4], 200, 3, 4, 5);
        for (j = 0; j < 5; ++j) {
            assert(scores[j].reserved == j + 3);
        }

        r.total = 200;
        record_stage_score(&r, &player);
        assert(r.place == 5);
        check_entry(&scores[4], 200, 3, 4, 5);

        /* scores compare as unsigned, so -1 outranks every other score */
        r.total = -1;
        record_stage_score(&r, &player);
        assert(r.place == 0);
        check_entry(scores, -1, 4, 3, 12);
        r.total = 501;
        record_stage_score(&r, &player);
        assert(r.place == 1);
        check_entry(scores, -1, 4, 3, 12);
        check_entry(scores + 1, 501, 4, 3, 12);
    }
}

static void time_tables(void)
{
    StageResults r = {.rank = 5, .stage = 22};
    /* group 4 keeps its times on page 13, and group 5 on page 17 */
    ScoreEntry *times = game_settings.records[13];
    GameSettings before;

    group = 4;
    stage = 22;
    player.character = 1;
    r.total = 32;
    record_stage_time(&r, &player);
    assert(r.place == 0);
    check_entry(times, TIME_32, 5, 1, 22);
    r.total = 31;
    player.character = 2;
    record_stage_time(&r, &player);
    assert(r.place == 0);
    check_entry(times, TIME_31, 5, 2, 22);
    check_entry(times + 1, TIME_32, 5, 1, 22);
    player.character = 3;
    record_stage_time(&r, &player);
    assert(r.place == 1);
    check_entry(times + 1, TIME_31, 5, 3, 22);

    group = 5;
    stage = r.stage = 27;
    r.total = GAME_TICKS_PER_SECOND;
    record_stage_time(&r, &player);
    check_entry(game_settings.records[17], 100, 5, 3, 27);

    before = game_settings;
    player.character = 16;
    r.place = 3;
    r.total = 1;
    record_stage_time(&r, &player);
    record_stage_score(&r, &player);
    assert(r.place == 3);
    assert(!memcmp(&before, &game_settings, sizeof before));
}

static void invalid_records(void)
{
    StageResults r = {.total = 1000, .rank = 3};
    GameSettings before = game_settings;
    int groups[] = {-1, 3, 6, INT_MAX};
    int times[] = {0, -1, INT_MAX};
    unsigned i;

    player.character = 0;
    stage = 6;
    mode = PLAY_STORY;
    group = 0;
    record_stage_score(&r, &player);
    group = 5;
    record_stage_score(&r, &player);
    stage = INT_MIN;
    record_stage_score(&r, &player);

    for (i = 0; i < sizeof groups / sizeof groups[0]; ++i) {
        group = groups[i];
        r.place = 0;
        record_stage_time(&r, &player);
        assert(r.place == RECORDS_PER_PAGE);
        record_stage_score(&r, &player);
    }
    group = 0;
    for (i = 0; i < sizeof times / sizeof times[0]; ++i) {
        r.total = times[i];
        record_stage_time(&r, &player);
        assert(r.place == RECORDS_PER_PAGE);
    }
    assert(!memcmp(&before, &game_settings, sizeof before));
}

int graffiti_count;
static int commits, clears;
static int *thresholds;

int *stage_rank_thresholds(void)
{
    return thresholds;
}

int stage_primary_id(void)
{
    return 0;
}

void commit_graffiti(void)
{
    ++commits;
}

void clear_trick_points(void)
{
    ++clears;
}

void set_graffiti_flag(int id, int value)
{
    game_settings.graffiti[id] = value;
}

static void ranks_and_progress(void)
{
    StageResults r = {.total = 3 * GAME_TICKS_PER_SECOND, .new_record = 1};
    int scores[] = {1, 2, 3, 4, 5};
    int times[] = {INT_MAX, 4, 3, 2, -1};

    rank_stage_time(&r, &player);
    assert(r.rank == 0);
    thresholds = times;
    rank_stage_time(&r, &player);
    assert(r.rank == 3);
    ++r.total;
    rank_stage_time(&r, &player);
    assert(r.rank == 2);
    thresholds = scores;
    rank_stage_score(&r, &player);
    assert(r.rank == 5);
    thresholds = 0;

    memset(&game_settings, 0, sizeof game_settings);
    group = 0;
    stage = -1;
    mode = PLAY_JET_GRAFFITI;
    graffiti_count = 4;
    destroy_results_task(&r);
    assert(!game_settings.characters[14]);
    assert(!graffiti_count && commits == 1 && clears == 1);

    stage = 1;
    game_settings.records[0][0].rank = 5;
    game_settings.records[0][1].rank = 6;
    game_settings.records[1][0].rank = 255;
    destroy_results_task(&r);
    assert(game_settings.progress[1] == 1);
    assert(game_settings.completion[0] == 25);
    assert(commits == 2 && clears == 2);
}

int main(void)
{
    stage_records();
    score_tables();
    time_tables();
    invalid_records();
    ranks_and_progress();
    return 0;
}
