/* an entry spawns its events on the update that its total rises to its
 * threshold. the total is its area's, or the stage's for area AREA_STAGE_TOTAL.
 * the stage total also adds the completed event targets that count toward
 * the goal */
#include "stage_triggers.h"
#include "stage_targets.h"
#include "stages/stage_events.h"

enum { AREA_COUNT = 6, AREA_STAGE_TOTAL = AREA_COUNT };

int previous_area_totals[AREA_COUNT], previous_stage_total;
int area_totals[AREA_COUNT], stage_total;
AreaThreshold *area_thresholds;

void spawn_threshold_events(Task *, StageEvent *);

void set_area_thresholds(Task *parent, AreaThreshold *list)
{
    unsigned i;

    area_thresholds = list;
    stage_total = 0;
    for (i = 0; i < AREA_COUNT; ++i) {
        area_totals[i] = 0;
    }
}

void delete_area_thresholds(Task *parent)
{
    AreaThreshold *entry = area_thresholds;

    if (entry) {
        for (; entry->threshold >= 0; ++entry) {
            delete_stage_events(entry->events);
        }
    }
}

void clear_area_thresholds(Task *parent)
{
    AreaThreshold *entry = area_thresholds;

    if (entry) {
        for (; entry->threshold >= 0; ++entry) {
            clear_stage_events(entry->events);
        }
    }
}

#pragma opt_common_subs off
void update_area_thresholds(Task *parent)
{
    AreaThreshold *entry = area_thresholds;
    unsigned i;

    if (entry) {
        previous_stage_total = stage_total;
        for (i = 0; i < AREA_COUNT; ++i) {
            previous_area_totals[i] = area_totals[i];
        }

        stage_total = stage_required_completed(parent) + event_target_total();
        for (i = 0; i < AREA_COUNT; ++i) {
            area_totals[i] = area_required_completed(parent, i);
        }

        for (; entry->threshold >= 0; ++entry) {
            unsigned area = entry->area;
            switch (area) {
            case AREA_STAGE_TOTAL:
                if (previous_stage_total < entry->threshold &&
                    stage_total >= entry->threshold) {
                    spawn_threshold_events(parent, entry->events);
                }
                break;
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                if (previous_area_totals[area] < entry->threshold &&
                    area_totals[area] >= entry->threshold) {
                    spawn_threshold_events(parent, entry->events);
                }
                break;
            }
        }
    }
}

void spawn_threshold_events(Task *parent, StageEvent *events)
{
    spawn_stage_events(parent, events);
}
