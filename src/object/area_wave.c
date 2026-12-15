#include "object/area_wave.h"

void remove_enemy_wave(AreaEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        AreaEvent *wave = &get_area_events()[event->value];
        if (wave->data.task) {
            delete_task(wave->data.task);
            wave->data.task = 0;
        }
    }
}

void stop_enemy_wave(AreaEvent *event)
{
    if (find_task(TASK_ENEMY_PARENT)) {
        event = &get_area_events()[event->value];
        if (event->data.task) {
            Task *child;
            for (child = event->data.task->child; child; child = child->next) {
                stop_enemy_group((EnemyGroup *)child);
            }
            event->data.task = 0;
        }
    }
}

void spawn_enemy_wave(Task *parent, int area, int wave)
{
    if (area_groups && area_groups[area] && area_groups[area][wave]) {
        EnemySpawn **list = area_groups[area][wave];
        EnemySpawn *spawns;
        while ((spawns = *list) != 0) {
            if (spawns) {
                create_enemy_group(parent, spawns);
            }
            ++list;
        }
    }
}

void area_begin(Task *task, int area)
{
}
void area_wave_started(Task *task, int area)
{
}
void area_wave_stopped(Task *task, int area)
{
    area_wave_deleted(task, area);
}
void area_wave_deleted(Task *task, int area)
{
}
void area_command(Task *task, unsigned value)
{
    request_enemy_bank(task, value);
}
void area_change(Task *task, int area)
{
}
void enemy_wave_slot_init(Task *task)
{
}
void enemy_wave_slot_destroy(Task *task)
{
    release_task_id(task->id);
}
void enemy_wave_slot_update(Task *task)
{
}
