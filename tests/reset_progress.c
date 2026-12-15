#include <assert.h>
#include <string.h>
#include "save/settings.h"
#include "task/transition.h"

/* reset_game_progress clears the first 90 of the 102 graffiti flags. it
 * then sets the first flag of each of the 3 sizes, 34 flags apart */
#define CLEARED_GRAFFITI 90
#define SIZES 3

GameSettings game_settings;
int garage_notice_seen[3];
static int calls, cleared;

void clear_texture_flags(int mask)
{
    assert(mask == TEXTURE_ALL);
    cleared++;
}

void set_graffiti_flag(int id, int value)
{
    if (calls < CLEARED_GRAFFITI) {
        assert(id == calls && !value);
    } else {
        assert(id == (calls - CLEARED_GRAFFITI) * GRAFFITI_PER_SIZE &&
               value == 1);
    }
    game_settings.graffiti[id] = value;
    calls++;
}

static void check_reset(int mode)
{
    int i, j;
    memset(&game_settings, 0x55, sizeof(game_settings));
    memset(garage_notice_seen, 0x55, sizeof(garage_notice_seen));
    calls = cleared = 0;
    reset_game_progress(mode);
    assert(calls == CLEARED_GRAFFITI + SIZES && cleared == 1);
    assert(game_settings.story_clear_count == 0 &&
           game_settings.story_route == 0);
    for (i = 0; i < GARAGE_SKATERS; i++) {
        assert(game_settings.characters[i] == (i == 0));
    }
    for (i = 0; i < 5; i++) {
        assert(game_settings.completion[i] == 0);
    }
    for (i = 0; i < 32; i++) {
        assert(game_settings.progress[i] == 0);
    }
    for (i = 0; i < 3; i++) {
        assert(!game_settings.selected_graffiti[i] && !garage_notice_seen[i]);
    }
    for (i = 0; i < 20; i++) {
        for (j = 0; j < 5; j++) {
            assert(!game_settings.records[i][j].score);
            assert(!game_settings.records[i][j].rank);
            assert(!game_settings.records[i][j].skater);
            assert(!game_settings.records[i][j].stage);
            assert(game_settings.records[i][j].reserved == 0x55);
        }
    }
    for (i = CLEARED_GRAFFITI; i < SIZES * GRAFFITI_PER_SIZE; i++) {
        assert(game_settings.graffiti[i] == 0x55);
    }
    assert(game_settings.sound_mode == 0x55 &&
           game_settings.vibration_disabled == 0x55);
    for (i = 0; i < CLEARED_GRAFFITI; i++) {
        assert(game_settings.graffiti[i] == (i % GRAFFITI_PER_SIZE == 0));
    }
}

int main(void)
{
    check_reset(0);
    check_reset(1);
    check_reset(2);
    return 0;
}
