#include "player/skater.h"
#include "task/stage.h"
#include "graffiti/graffiti.h"
#include "menu/results.h"
#include "save/settings.h"
#include "hud/trick_display.h"

static inline void unlock_tags(int index)
{
    set_graffiti_flag(index, 1);
    set_graffiti_flag(index + GRAFFITI_PER_SIZE, 1);
    set_graffiti_flag(index + GRAFFITI_PER_SIZE * 2, 1);
}

#ifdef __MWERKS__
#define SETTINGS_OFFSET(member) ((unsigned)&((GameSettings *)0)->member)
#define SETTINGS_BYTE(off)                                                     \
    (*(unsigned char *)((off) + (unsigned)&game_settings))
#define COMPLETION(n)                                                          \
    (*(unsigned char *)((unsigned)&game_settings +                             \
                        SETTINGS_OFFSET(completion[n])))
#else
#include <stddef.h>
#define SETTINGS_OFFSET(member) offsetof(GameSettings, member)
#define SETTINGS_BYTE(off) (((unsigned char *)&game_settings)[off])
#define COMPLETION(n) game_settings.completion[n]
#endif

#define SET_IF_EMPTY(member, value)                                            \
    do {                                                                       \
        GameSettings *settings = &game_settings;                               \
        if (!game_settings.member)                                             \
            settings->member = (value);                                        \
    } while (0)

#ifdef __MWERKS__
#define RANK(page, slot) ((signed char)game_settings.records[page][slot].rank)
#else
static int saved_rank(int page, int slot)
{
    int rank = game_settings.records[page][slot].rank;
    return rank < RECORD_RANKS ? rank : 0;
}
#define RANK(page, slot) saved_rank(page, slot)
#endif

#define ADJUST_PROGRESS(district, page)                                        \
    game_settings.completion[district] +=                                      \
        progress_ignored[RANK(page, 0)] - progress_ignored[RANK(page, 1)]

/* @bug Jet Graffiti reads the RECORD_CRUSH page, and Jet Crush reads the
 * RECORD_GRAFFITI page. a new best trades the old best's share of
 * completion for its own. both shares come from progress_ignored, whose
 * zeros hide the swap */
#define CHALLENGE_PROGRESS(district)                                           \
    if (results->new_record) {                                                 \
        switch (get_play_state()) {                                            \
        case PLAY_JET_GRAFFITI:                                                \
            ADJUST_PROGRESS(district, STORY_PAGE(district) + RECORD_CRUSH);    \
            break;                                                             \
        case PLAY_JET_TECHNIQUE:                                               \
            ADJUST_PROGRESS(district,                                          \
                            STORY_PAGE(district) + RECORD_TECHNIQUE);          \
            break;                                                             \
        case PLAY_JET_CRUSH:                                                   \
            ADJUST_PROGRESS(district, STORY_PAGE(district) + RECORD_GRAFFITI); \
            break;                                                             \
        }                                                                      \
    }

#define FINISH_DISTRICT(district, character, tags)                             \
    if (COMPLETION(district) >= 100) {                                         \
        settings->completion[district] = 100;                                  \
        game_settings.characters[character] = SKATER_AVAILABLE;                \
        unlock_tags(tags);                                                     \
    }

void destroy_results_task(StageResults *results)
{
    int stage, event;
    unsigned group;

    event = stage_primary_id();
#ifdef JGR_SETTINGS_TEXTURE
    read_settings_texture();
#endif
    stage = get_stage_id();
#ifdef __MWERKS__
    if (stage < PROGRESS_SLOTS) {
#else
    if ((unsigned)stage < sizeof game_settings.progress) {
#endif
        game_settings.progress[stage] = MISSION_CLEARED;
        switch (stage) {
        case PROGRESS_INTRO:
            if (event == RECRUIT_GUM) {
                game_settings.characters[SKATER_GUM] = SKATER_AVAILABLE;
                unlock_tags(1);
            } else if (event == RECRUIT_TAB) {
                game_settings.characters[SKATER_TAB] = SKATER_AVAILABLE;
                unlock_tags(2);
            }
            break;
        case PROGRESS_SHIBUYA_4:
            SET_IF_EMPTY(characters[SKATER_PIRANHA], SKATER_CHALLENGER);
            break;
        case PROGRESS_SHIBUYA_3:
            game_settings.characters[SKATER_COMBO] = SKATER_CHALLENGER;
            game_settings.characters[SKATER_CUBE] = SKATER_CHALLENGER;
            break;
        case PROGRESS_KOGANE_1:
            SET_IF_EMPTY(characters[SKATER_GARAM], SKATER_CHALLENGER);
            SET_IF_EMPTY(story_route, STORY_KOGANE_FIRST);
            break;
        case PROGRESS_BENTEN_1:
            SET_IF_EMPTY(characters[SKATER_MEW], SKATER_CHALLENGER);
            SET_IF_EMPTY(story_route, STORY_BENTEN_FIRST);
            break;
        case PROGRESS_BENTEN_3:
            SET_IF_EMPTY(characters[SKATER_YOYO], SKATER_CHALLENGER);
            break;
        case PROGRESS_KOGANE_4:
            SET_IF_EMPTY(characters[SKATER_SLATE], SKATER_CHALLENGER);
            break;
        case PROGRESS_PIRANHA:
            if (event == RECRUIT_PIRANHA) {
                game_settings.characters[SKATER_PIRANHA] = SKATER_AVAILABLE;
                unlock_tags(4);
            }
            break;
        case PROGRESS_COMBO_AND_CUBE:
            if (event == RECRUIT_COMBO_AND_CUBE) {
                game_settings.characters[SKATER_CUBE] = SKATER_AVAILABLE;
                game_settings.characters[SKATER_COMBO] = SKATER_AVAILABLE;
                unlock_tags(3);
                unlock_tags(7);
            }
            break;
        case PROGRESS_GARAM:
            if (event == RECRUIT_GARAM) {
                game_settings.characters[SKATER_GARAM] = SKATER_AVAILABLE;
                unlock_tags(5);
            }
            break;
        case PROGRESS_POTS:
            if (event == RECRUIT_POTS) {
                game_settings.characters[SKATER_POTS] = SKATER_AVAILABLE;
            }
            break;
        case PROGRESS_SLATE:
            game_settings.characters[SKATER_SLATE] = SKATER_AVAILABLE;
            unlock_tags(9);
            break;
        case PROGRESS_MEW:
            if (event == RECRUIT_MEW) {
                game_settings.characters[SKATER_MEW] = SKATER_AVAILABLE;
                unlock_tags(6);
            }
            break;
        case PROGRESS_YOYO:
            game_settings.characters[SKATER_YOYO] = SKATER_AVAILABLE;
            unlock_tags(8);
            break;
        case PROGRESS_FINAL:
            /* the story starts over, but the intro and the recruitment
             * missions stay cleared */
            game_settings.progress[PROGRESS_SHIBUYA_1] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_SHIBUYA_2] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_SHIBUYA_3] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_SHIBUYA_4] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_KOGANE_1] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_KOGANE_2] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_KOGANE_3] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_KOGANE_4] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BENTEN_1] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BENTEN_2] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BENTEN_3] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BENTEN_4] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BENTEN_5] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_FINAL] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_BANTAM] = MISSION_UNCLEARED;
            game_settings.progress[PROGRESS_GRIND_SQUARE] = MISSION_UNCLEARED;
            game_settings.story_route = STORY_NO_ROUTE;
            if ((unsigned)game_settings.story_clear_count < ~0U) {
                game_settings.story_clear_count =
                    (unsigned)game_settings.story_clear_count + 1;
            }
            break;
        case PROGRESS_GRIND_SQUARE:
            break;
        }
    }
    commit_graffiti();

    group = stage_group();
    switch (group) {
    case STAGE_SHIBUYA:
        if (stage > PROGRESS_INTRO && stage < PROGRESS_PIRANHA) {
            GameSettings *settings = &game_settings;
            game_settings.completion[DISTRICT_SHIBUYA] =
                progress_quarters[RANK(STORY_PAGE(DISTRICT_SHIBUYA), 0)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_SHIBUYA), 1)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_SHIBUYA), 2)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_SHIBUYA), 3)];
            FINISH_DISTRICT(DISTRICT_SHIBUYA, SKATER_LOVE_SHOCKERS, 32)
        }
        CHALLENGE_PROGRESS(DISTRICT_SHIBUYA)
        break;
    case STAGE_KOGANE:
        if (stage > PROGRESS_INTRO && stage < PROGRESS_PIRANHA) {
            GameSettings *settings;
            game_settings.completion[DISTRICT_KOGANE] =
                progress_quarters[RANK(STORY_PAGE(DISTRICT_KOGANE), 0)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_KOGANE), 1)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_KOGANE), 2)] +
                progress_quarters[RANK(STORY_PAGE(DISTRICT_KOGANE), 3)];
            settings = &game_settings;
            FINISH_DISTRICT(DISTRICT_KOGANE, SKATER_POISON_JAM, 30)
        }
        CHALLENGE_PROGRESS(DISTRICT_KOGANE)
        break;
    case STAGE_BENTEN:
        if (stage > PROGRESS_INTRO && stage < PROGRESS_PIRANHA) {
            GameSettings *settings;
            game_settings.completion[DISTRICT_BENTEN] =
                progress_fifths[RANK(STORY_PAGE(DISTRICT_BENTEN), 0)] +
                progress_fifths[RANK(STORY_PAGE(DISTRICT_BENTEN), 1)] +
                progress_fifths[RANK(STORY_PAGE(DISTRICT_BENTEN), 2)] +
                progress_fifths[RANK(STORY_PAGE(DISTRICT_BENTEN), 3)] +
                progress_fifths[RANK(STORY_PAGE(DISTRICT_BENTEN), 4)];
            settings = &game_settings;
            FINISH_DISTRICT(DISTRICT_BENTEN, SKATER_NOISE_TANKS, 31)
        }
        CHALLENGE_PROGRESS(DISTRICT_BENTEN)
        break;
    case STAGE_BANTAM:
        if (stage == PROGRESS_BANTAM) {
            game_settings.completion[DISTRICT_BANTAM] =
                progress_full[RANK(STORY_PAGE(DISTRICT_BANTAM), 0)];
        }
        CHALLENGE_PROGRESS(DISTRICT_BANTAM)
        break;
    case STAGE_GRIND_SQUARE:
        if (stage == PROGRESS_GRIND_SQUARE) {
            game_settings.completion[DISTRICT_GRIND_SQUARE] =
                progress_full[RANK(STORY_PAGE(DISTRICT_GRIND_SQUARE), 0)];
        }
        CHALLENGE_PROGRESS(DISTRICT_GRIND_SQUARE)
        {
            unsigned offset = SETTINGS_OFFSET(characters[SKATER_POTS]);
            if (!SETTINGS_BYTE(offset) &&
                game_settings.story_route == STORY_KOGANE_FIRST &&
                game_settings.completion[DISTRICT_SHIBUYA] >= 100 &&
                game_settings.completion[DISTRICT_KOGANE] >= 100 &&
                game_settings.completion[DISTRICT_BENTEN] >= 100 &&
                game_settings.completion[DISTRICT_BANTAM] >= 100 &&
                game_settings.completion[DISTRICT_GRIND_SQUARE] >= 100) {
                game_settings.characters[SKATER_POTS] = SKATER_CHALLENGER;
            }
        }
        break;
    }
    {
        unsigned offset = SETTINGS_OFFSET(characters[SKATER_GOJI]);
        if (!SETTINGS_BYTE(offset) &&
            game_settings.completion[DISTRICT_BANTAM] >= 100 &&
            game_settings.completion[DISTRICT_GRIND_SQUARE] >= 100 &&
            game_settings.story_clear_count) {
            game_settings.characters[SKATER_GOJI] = SKATER_AVAILABLE;
            unlock_tags(33);
        }
    }
    clear_trick_points();
    graffiti_count = 0;
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
}
