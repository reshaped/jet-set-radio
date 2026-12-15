#include "stages/stage_time.h"
#include "object/area_wave.h"
#include "object/area_message.h"
#include "object/area_events.h"
#include "game.h"

int region_tick;
EnemyRegions ***area_regions;
EnemySpawn ****area_groups;
AreaEvent **area_scripts;

void init_area_objects(Task *parent, EnemyRegions ***regions,
                       EnemySpawn ****groups, AreaEvent **scripts, int area)
{
    area_regions = regions;
    area_groups = groups;
    area_scripts = scripts;
    prepare_enemy_regions();
    area_begin(parent, area);
    set_area_event_callback(area_event);
    enemy_regions = 0;
    if (area_regions) {
        if (area_regions[area] && area_regions[area][0]) {
            enemy_regions = area_regions[area][0];
        } else {
            unsigned i;
            for (i = 0; i < AREA_COUNT; ++i) {
                if (area_regions[i] && area_regions[i][0]) {
                    enemy_regions = area_regions[i][0];
                }
            }
        }
    }
    if (area_scripts) {
        set_area_events(area_scripts[area], area);
    }
}

void stop_area_objects(Task *parent)
{
    unsigned i;
    for (i = 0; i < AREA_COUNT; ++i) {
        stop_object_area(parent, i);
    }
}

void clear_area_objects(Task *parent)
{
    if (area_scripts) {
        unsigned i;
        for (i = 0; i < AREA_COUNT; ++i) {
            clear_area_waves(area_scripts[i]);
        }
    }
}

void update_area_objects(Task *parent, Vec3 *position)
{
    /* the port's arm keeps the counter below 4, where the original's runs
     * on. it also skips an area outside the tables */
#ifdef NONMATCHING
    region_tick = (region_tick + 1) & 3;
    if (((region_tick + 1) & 3) == 0) {
        int area = get_stage_area();
        if (area >= 0 && area < AREA_COUNT && area_regions &&
            area_regions[area]) {
#else
    if (((++region_tick + 1) & 3) == 0) {
        int area = get_stage_area();
        if (area_regions && area_regions[area]) {
#endif
            EnemyRegions **list = area_regions[area];
            while (*list) {
                if (find_enemy_region(*list, position) >= 0) {
                    enemy_regions = *list;
                    break;
                }
                ++list;
            }
        }
    }
}

void area_change_below_passage(Task *parent, int area)
{
    if ((unsigned)area < PASSAGE) {
        area_change(parent, area);
    }
}

void start_object_area(Task *parent, unsigned area)
{
    EnemyParent *owner = (EnemyParent *)find_task(TASK_ENEMY_PARENT);
    if (owner && !owner->slots[area] && area_scripts) {
        AreaEvent *wave;
        set_area_events(area_scripts[area], area);
        wave = current_area_wave(area_scripts[area], area);
        if (wave) {
            start_enemy_wave(parent, wave, area);
            set_stage_area_elapsed(AREA_EVENT_TICK(wave->second), area);
        }
    }
}

void stop_object_area(Task *parent, unsigned area)
{
    EnemyParent *owner = (EnemyParent *)find_task(TASK_ENEMY_PARENT);
    if (owner && owner->slots[area]) {
        delete_task(owner->slots[area]);
        owner->slots[area] = 0;
        if (area_scripts) {
            clear_area_waves(area_scripts[area]);
        }
    }
}

#define SEND_MESSAGE(lang)                                                     \
    area_message(find_task(TASK_AREA_MESSAGE), event->value, event->data.text, \
                 lang)

void area_event(AreaEvent *event, int area)
{
    Task *stage = find_task(TASK_STAGE);
    switch (event->type) {
    case AREA_WAVE:
        start_enemy_wave(stage, event, area);
        area_wave_started(stage, area);
        break;
    case AREA_STOP:
        stop_enemy_wave(event);
        area_wave_stopped(stage, area);
        break;
    case AREA_DELETE:
        remove_enemy_wave(event);
        area_wave_deleted(stage, area);
        break;
    case AREA_MESSAGE:
        SEND_MESSAGE(LANGUAGE_JAPANESE);
        break;
    case AREA_MESSAGE_JP:
        SEND_MESSAGE(LANGUAGE_JAPANESE);
        break;
    case AREA_MESSAGE_EN:
        SEND_MESSAGE(LANGUAGE_ENGLISH);
        break;
    case AREA_MESSAGE_DE:
        SEND_MESSAGE(LANGUAGE_GERMAN);
        break;
    case AREA_MESSAGE_FR:
        SEND_MESSAGE(LANGUAGE_FRENCH);
        break;
    case AREA_MESSAGE_ES:
        /* @bug the case falls through, so with the game in Italian a Spanish
         * event sends its text and track as well */
        SEND_MESSAGE(LANGUAGE_SPANISH);
        /* fall through */
    case AREA_MESSAGE_IT:
        SEND_MESSAGE(LANGUAGE_ITALIAN);
        break;
    case AREA_COMMAND:
        area_command(stage, event->value);
        break;
    }
}
