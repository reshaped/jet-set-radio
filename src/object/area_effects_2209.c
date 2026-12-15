#define EFFECT_ID TASK_GRAFFITI_PICKUPS
#include "object/area_effects.h"
#include "save/settings.h"
#include "graffiti/graffiti.h"

enum { GRAFFITI_COUNT = sizeof(game_settings.graffiti) };

/* the designs collected since set_graffiti_spawns, which commit_graffiti
 * unlocks in game_settings */
int collected_graffiti[GRAFFITI_COUNT];

void commit_graffiti(void)
{
    unsigned i;
    for (i = 0; i < GRAFFITI_COUNT; ++i) {
        if (collected_graffiti[i]) {
            game_settings.graffiti[i] = 1;
        }
    }
}

int graffiti_index(int id)
{
    return id;
}

void collect_graffiti(EffectSpawn *spawn)
{
    if (spawn) {
        int id = graffiti_index(spawn->index);
        spawn->disabled = 1;
        /* the notice prints the design's number, which counts from 1 */
        show_graffiti(id + 1, 1);
        collected_graffiti[id] = 1;
        ++stage_graffiti_count;
    }
}

void set_graffiti_spawns(Task *parent, EffectSpawn ***lists)
{
    unsigned i;
    EffectSpawn **list;
    unsigned j;
    stage_graffiti_count = 0;
    for (j = 0; j < GRAFFITI_COUNT; ++j) {
        collected_graffiti[j] = 0;
    }
    spawns = lists;
    if (lists) {
        for (i = 0; i < AREA_COUNT; ++i) {
            list = spawns[i];
            if (list) {
                while (*list) {
                    EffectSpawn *spawn = *list;
                    spawn->disabled =
                        game_settings.graffiti[graffiti_index(spawn->index)] !=
                        0;
                    ++list;
                }
            }
        }
    }
    for (i = 0; i < AREA_COUNT; ++i) {
        requested[i] = 0;
    }
    suspended = 0;
}

#include "object/area_effect_setup.inc"

int stage_graffiti_count;
