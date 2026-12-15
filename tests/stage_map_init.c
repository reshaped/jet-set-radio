#include <assert.h>
#include <string.h>
#include "save/settings.h"
#include "task/scene.h"
#include "menu/garage_menu.h"
#include "menu/stage_map.h"

unsigned char demo_buffer[0x500];
GameSettings game_settings;
static GarageMenu menu;
static Scene scene;

Task *find_task(int id)
{
    if (id == TASK_SCENE) {
        return &scene.task;
    }
    assert(id == TASK_GARAGE);
    return &menu.task;
}

#define BIT(i) (1U << (i))

/* story marker i opens once every mission in needs is cleared. it closes
 * again once its own mission is cleared */
static const struct {
    unsigned needs;
    int mission;
} story[] = {{0, 1},
             {BIT(1), 2},
             {BIT(2) | BIT(7) | BIT(11), 3},
             {BIT(27), 4},
             {BIT(1), 5},
             {BIT(5), 6},
             {BIT(6), 7},
             {BIT(27), 8},
             {BIT(1), 9},
             {BIT(9), 10},
             {BIT(10), 11},
             {BIT(27), 12},
             {BIT(4) | BIT(8) | BIT(12), 13},
             {BIT(13), 21}};

static void check(unsigned done, int recruited, int story_clears,
                  int show_cover)
{
    StageMap map = {0};
    int i, first = -1;
    static const int recruits[] = {5, 4, 8};

    for (i = 0; i < 32; ++i) {
        game_settings.progress[i] = done & BIT(i) ? 1 : 2;
    }
    for (i = 0; i < 3; ++i) {
        game_settings.characters[recruits[i]] = recruited & BIT(i) ? 1 : 2;
    }
    game_settings.story_clear_count = story_clears;
    menu.new_character = show_cover;
    map.state = 42;
    map.selected = 7;
    map.show_cover = -1;
    map.drive = 12;
    map.scanning = 29;
    memset(map.marker_states, 0xff, sizeof(map.marker_states));
    for (i = 0; i < MAP_MARKERS; ++i) {
        map.frames[i] = 6.25F;
    }
    init_stage_map_task(&map.task);

    assert(map.state == 0 && map.stage_group == 2 && map.stage_index == 7);
    assert(map.show_cover == show_cover);
    assert(map.drive == 12 && map.scanning == 29);
    for (i = 0; i < MAP_MARKERS; ++i) {
        int available;
        if (i < MARKER_SHIBUYA_GRAFFITI) {
            available = (story[i].needs & done) == story[i].needs &&
                        !(done & BIT(story[i].mission));
        } else if (i == MARKER_GRIND_CITY) {
            available = story_clears;
        } else {
            int district = (i - MARKER_SHIBUYA_GRAFFITI) / 3;
            int slot = (i - MARKER_SHIBUYA_GRAFFITI) % 3;
            if (slot == 2) {
                available = recruited & BIT(district);
            } else {
                available =
                    story_clears || (done & BIT(3 + 4 * district + slot));
            }
        }
        assert(map.marker_states[i] ==
               (available ? MARKER_OPEN : MARKER_HIDDEN));
        assert(map.frames[i] == 0.0F);
        if (first < 0 && available) {
            first = i;
        }
    }
    assert(map.selected == (first < 0 ? 0 : first));
}

int main(void)
{
    unsigned mask;
    scene.selection.stage_group = 2;
    scene.selection.stage_index = 7;
    /* bits 0 to 12 of mask clear missions 1 to 13. bits 13 and 14 clear
     * missions 21 and 27. bits 15 to 17 recruit the three skaters, and bit
     * 18 sets a story clear */
    for (mask = 0; mask < (1U << 19); ++mask) {
        unsigned done = (mask & 0x1fffU) << 1;
        int recruited = (mask >> 15) & 7;
        if (mask & BIT(13)) {
            done |= BIT(21);
        }
        if (mask & BIT(14)) {
            done |= BIT(27);
        }
        check(done, recruited, mask & BIT(18) ? -1 : 0, recruited != 7);
    }
    /* repeat the sweep's first case without the cover */
    check(0, 0, 0, 0);
    return 0;
}
