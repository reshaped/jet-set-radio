#include "archives/enemy_cache.h"
#include "event_handlers.h"
#include "stages/stage_parents.h"
#include "object/mission_set.h"
#include "stage_triggers.h"
#include "task/factories.h"
#include "object/route_guide.h"

#define SELECTION_EFFECTS_END ((EnemyEffectScene *)-1)

void dispatch_selection_event(Task *parent, StageEvent *events);

static SelectionEvent *selection_events;
static RouteGuide *selection_guide;

void set_selection_events(Task *parent, SelectionEvent *data)
{
    Task *owner;
    SelectionEvent *entry;
    selection_events = data;
    selection_events_enabled = 1;
    owner = find_task(TASK_SELECTION_EVENTS);
    if (owner && selection_events) {
        selection_guide = (RouteGuide *)create_route_guide(owner);
    }
    entry = selection_events;
    if (entry) {
        while (entry->source) {
            entry->fired = 0;
            ++entry;
        }
    }
}

void delete_selection_events(Task *parent)
{
    SelectionEvent *entry = selection_events;
    if (entry) {
        while (entry->source) {
            delete_stage_events(entry->events);
            ++entry;
        }
    }
    if (selection_guide) {
        delete_task(&selection_guide->task);
        selection_guide = 0;
    }
}

void clear_selection_events(Task *parent)
{
    SelectionEvent *entry = selection_events;
    if (entry) {
        while (entry->source) {
            clear_stage_events(entry->events);
            ++entry;
        }
    }
    selection_guide = 0;
}

void enable_selection_events(int enabled)
{
    selection_events_enabled = enabled;
}

void reset_selection_events(void)
{
    SelectionEvent *entry = stage_selection_events();
    if (entry) {
        while (entry->source) {
            StageEventData *data;
            entry->fired = 0;
            data = &entry->source->data;
            data->values[1] = 0;
            ++entry;
        }
    }
}

void update_selection_events(Task *parent)
{
    SelectionEvent *entry = selection_events;
    if (selection_guide) {
        if (selection_guide->flags & ROUTE_REACHED) {
            if (entry) {
                while (entry->source) {
                    StageEvent *source = entry->source;
                    if (selection_events_enabled && source &&
                        source->type == EVENT_SHOW_SELECTION) {
                        StageEventData *data = &source->data;
                        if (data->values[1] && !entry->fired) {
                            entry->fired = 1;
                            dispatch_selection_event(parent, entry->events);
                        }
                    }
                    ++entry;
                }
            }
        } else {
            /* entries wait for the guide to lose ROUTE_REACHED, so a reach
             * from before the selection fires nothing */
            selection_events_enabled = 1;
        }
    }
}

void dispatch_selection_event(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}

RouteGuideData *mission_selection(int index)
{
    RouteGuideData **table = mission_selection_table();
    return table ? table[index] : 0;
}

/* row index holds an effect scene for each target of a route graph, in the
 * targets' order. SELECTION_EFFECTS_END ends the row. null when the mission
 * has no rows */
EnemyEffectScene **mission_selection_effects(int index)
{
    EnemyEffectScene ***table = mission_selection_effect_table();
    return table ? table[index] : 0;
}

void show_mission_selection(Task *parent, StageEvent *event)
{
    if (find_task(TASK_SELECTION_EVENTS)) {
        StageEventData *data = &event->data;
        RouteGuideData *selection = mission_selection(data->values[0]);
        if (selection) {
            reset_selection_events();
            enable_selection_events(0);
            set_route_guide_data(selection);
            data->values[1] = 1;
        }
    }
}

void hide_mission_selection(Task *parent, StageEvent *event)
{
    if (find_task(TASK_SELECTION_EVENTS)) {
        set_route_guide_data(0);
        reset_selection_events();
    }
}

void play_selection_effect(Task *parent, StageEvent *event)
{
    Task *owner = find_task(TASK_SELECTION_EVENTS);
    if (owner) {
        StageEventData *data = &event->data;
        EnemyEffectScene **effects = mission_selection_effects(data->values[0]);
        int type, enemy_count, selected;
        unsigned scene_count;

        get_route_guide_selection(&type, &enemy_count, &selected);
        scene_count = 0;
        if (effects) {
            while (effects[scene_count] != SELECTION_EFFECTS_END) {
                ++scene_count;
            }
        }
        if ((unsigned)selected < scene_count) {
            start_enemy_effect(owner, type, enemy_count, effects[selected]);
        }
    }
}
