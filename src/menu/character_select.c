#include "player/skater.h"
#include "object/scene_load.h"
#include "menu/character_select.h"
#include "task/scene.h"
#include "save/settings.h"

int skater_by_slot[GARAGE_SKATERS];
signed char skater_available[GARAGE_SKATERS];

void init_character_select(Task *task, void *arg)
{
    CharacterSelect *menu = (CharacterSelect *)task;
    menu->state = SKATER_SELECT_START;
    menu->mode = (unsigned long)arg;
    menu->player_slot = 0;
    menu->pose_ticks = 0;
    menu->confirmed = 0;
    ensure_scene_loader();
}

void prepare_skater_list(CharacterSelect *menu)
{
    int count = 0;
    long i;
    Scene *scene = (Scene *)find_task(TASK_SCENE);

    for (i = 0; i < GARAGE_SKATERS; ++i) {
        garage_active_motions[i] = garage_idle_motions_a[i];
        garage_frames[i] = 0;
        if (game_settings.characters[i] == SKATER_AVAILABLE) {
            skater_available[i] = 1;
            ++count;
        } else {
            skater_available[i] = -1;
        }
        skater_by_slot[slot_by_skater[i]] = i;
    }
    if (!count) {
        skater_available[SKATER_BEAT] = 1;
        ++count;
    }

    /* @bug in SELECT_WITH_RIVAL, the player's pick can't take the rival, even
     * when no other skater is available. the pick then has no skater left,
     * and the search below loops forever. the port takes the rival out only
     * while more than one skater is available. both of the port's conditions
     * also check the scene and the skater ID */
    if (!menu->player_slot) {
#ifdef NONMATCHING
        if (menu->mode == SELECT_WITH_RIVAL && count > 1 && scene &&
            (unsigned)scene->selected_skater < GARAGE_SKATERS) {
#else
        if (menu->mode == SELECT_WITH_RIVAL) {
#endif
            skater_available[scene->selected_skater] = -1;
        }
        menu->selected_slot = slot_by_skater[SKATER_BEAT];
    } else {
#ifdef NONMATCHING
        if (count > 1 && scene &&
            (unsigned)scene->selection.character < GARAGE_SKATERS) {
#else
        if (count > 1) {
#endif
            skater_available[scene->selection.character] = -1;
        }
        if (++menu->selected_slot == GARAGE_SKATERS) {
            menu->selected_slot = 0;
        }
    }
    while (skater_available[skater_by_slot[menu->selected_slot]] < 0) {
        if (++menu->selected_slot == GARAGE_SKATERS) {
            menu->selected_slot = 0;
        }
    }
}
