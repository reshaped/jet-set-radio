#include <assert.h>
#include "object/area_wave.h"

static EnemyParent owner;
static Task caller, slot, wave, replacement;
static Task *found;
static AreaEvent event;
static EnemySpawn records[2];
static EnemySpawn *list[] = {records, records + 1, 0};
static EnemySpawn **waves[] = {0, list};
static EnemySpawn ***areas[AREA_COUNT];
EnemySpawn ****area_groups = areas;

static int area, reservations, creates, groups, replace_slot;
static int failed_id, failed_create;

Task *find_task(int id)
{
    assert(id == 2211);
    return found;
}

int reserve_task_id(unsigned first, unsigned last)
{
    assert(first == 1693 && last == 1948);
    ++reservations;
    if (replace_slot) {
        owner.slots[area] = &replacement;
    }
    return reservations == failed_id ? -1 : 1692 + reservations;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(update == enemy_wave_slot_update && !draw);
    assert(init == enemy_wave_slot_init && destroy == enemy_wave_slot_destroy);
    assert(size == sizeof(Task) && !flags && id == 1692 + reservations);
    assert(parent == (owner.slots[area] ? owner.slots[area] : &owner.task));
    if (++creates == failed_create) {
        return 0;
    }
    return parent == &owner.task ? &slot : &wave;
}

EnemyGroup *create_enemy_group(Task *parent, EnemySpawn *spawns)
{
    assert(parent == &wave && event.data.task == parent);
    assert(groups < 2 && spawns == &records[groups]);
    ++groups;
    return 0;
}

AreaEvent *get_area_events(void)
{
    assert(0);
    return 0;
}
void delete_task(Task *task)
{
    (void)task;
    assert(0);
}
void stop_enemy_group(EnemyGroup *group)
{
    (void)group;
    assert(0);
}
void release_task_id(unsigned id)
{
    (void)id;
    assert(0);
}
void request_enemy_bank(Task *parent, unsigned type)
{
    (void)parent;
    (void)type;
    assert(0);
}

static void start(int ids, int tasks, int spawned)
{
    reservations = creates = groups = 0;
    start_enemy_wave(&caller, &event, area);
    assert(reservations == ids && creates == tasks && groups == spawned);
}

int main(void)
{
    event.value = 1;
    start(0, 0, 0);
    found = &owner.task;
    for (area = 0; area < AREA_COUNT; ++area) {
        int i;
        areas[area] = waves;
        failed_id = 1;
        start(1, 0, 0);
        assert(!owner.slots[area] && !event.data.task);

        failed_id = 0;
        failed_create = 1;
        start(1, 1, 0);
        assert(!owner.slots[area] && !event.data.task);

        failed_create = 0;
        failed_id = 2;
        start(2, 1, 0);
        assert(owner.slots[area] == &slot && !event.data.task);

        failed_id = 0;
        failed_create = 1;
        start(1, 1, 0);
        assert(owner.slots[area] == &slot && !event.data.task);

        /* the wave's reservation replaces the area's slot. start_enemy_wave
         * reads the slot again after it reserves the wave's ID, so the wave
         * goes under the replacement */
        failed_create = 0;
        replace_slot = 1;
        start(1, 1, 2);
        assert(owner.slots[area] == &replacement && event.data.task == &wave);
        replace_slot = 0;
        start(0, 0, 0);

        owner.slots[area] = 0;
        event.data.task = 0;
        start(2, 2, 2);
        assert(owner.slots[area] == &slot && event.data.task == &wave);
        owner.slots[area] = 0;
        event.data.task = 0;
        areas[area] = 0;
        for (i = 0; i < AREA_COUNT; ++i) {
            assert(!owner.slots[i]);
        }
    }
    return 0;
}
