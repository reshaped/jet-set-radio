#include <assert.h>
#include <string.h>
#include "object/area_pickup.h"
#define EFFECT_ID TEST_EFFECT_ID
#include "object/area_effects.h"

#if EFFECT_ID == TASK_SPRAY_CANS
#define FIRST 1949
#define LAST 2076
typedef SprayCan Pickup;
#define INIT init_spray_can
#define UPDATE update_spray_can
#define DRAW draw_spray_can
#define DESTROY destroy_spray_can
#elif EFFECT_ID == TASK_HEALTH_PICKUPS
#define FIRST 2077
#define LAST 2140
typedef AreaPickup Pickup;
#define INIT init_item_pickup
#define UPDATE update_item_pickup
#define DRAW draw_item_pickup
#define DESTROY destroy_item_pickup
#else
#define FIRST 2141
#define LAST 2204
typedef AreaPickup Pickup;
#define INIT init_graffiti_pickup
#define UPDATE update_graffiti_pickup
#define DRAW draw_graffiti_pickup
#define DESTROY destroy_graffiti_pickup
#endif

int suspended;
EffectSpawn ***spawns;
static EffectParent effects;
static Task slot, replacement;
static EffectSpawn entries[5], *list[5], **areas[AREA_COUNT];
static int lookups, reserves, slots, pickups;
static int missing, fail_slot, fail_reserve, replace;
static EffectSpawn *seen[4];
#define AREA 3

static void reset(void)
{
    int i;
    memset(&effects, 0, sizeof(effects));
    memset(entries, 0, sizeof(entries));
    for (i = 0; i < 4; ++i) {
        list[i] = &entries[i];
    }
    areas[AREA] = list;
    spawns = areas;
    suspended = lookups = reserves = slots = pickups = 0;
    missing = fail_slot = fail_reserve = replace = 0;
}

void slot_update(Task *t)
{
    (void)t;
}
void slot_init(Task *t)
{
    (void)t;
}
void slot_destroy(Task *t)
{
    (void)t;
}
void INIT(Pickup *p, EffectSpawn *arg)
{
    (void)p;
    (void)arg;
}
void UPDATE(Pickup *p)
{
    (void)p;
}
void DRAW(Pickup *p)
{
    (void)p;
}
void DESTROY(Pickup *p)
{
    (void)p;
}

Task *find_task(int id)
{
    assert(id == EFFECT_ID);
    ++lookups;
    return missing ? 0 : &effects.task;
}

int reserve_task_id(unsigned first, unsigned last)
{
    assert(first == FIRST && last == LAST);
    ++reserves;
    if (replace && reserves == 2) {
        effects.slots[AREA] = &replacement;
        list[0] = &entries[4];
    }
    return reserves == fail_reserve ? -1 : FIRST + reserves - 1;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &effects.task && update == slot_update && !draw);
    assert(init == slot_init && destroy == slot_destroy && !flags);
    assert(size == sizeof(Task) && id == FIRST);
    ++slots;
    return fail_slot ? 0 : &slot;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(parent == (replace ? &replacement : &slot));
    assert(update == (TaskCallback)UPDATE && draw == (TaskCallback)DRAW);
    assert(init == (TaskInit)INIT && destroy == (TaskCallback)DESTROY);
    assert(size == sizeof(Pickup) && id == FIRST + reserves - 1 && !flags);
    assert(pickups < 4);
    seen[pickups++] = arg;
    return 0;
}

static void test_guards(void)
{
    reset();
    suspended = 1;
    start_slot(0, AREA);
    suspended = 0;
    start_slot(0, PASSAGE);
    start_slot(0, (unsigned)-1);
    spawns = 0;
    start_slot(0, AREA);
    assert(!lookups);
    spawns = areas;
    missing = 1;
    start_slot(0, AREA);
    missing = 0;
    effects.slots[AREA] = &slot;
    start_slot(0, AREA);
    assert(lookups == 2 && !reserves && !slots && !pickups);
}

static void test_slot_creation(void)
{
    reset();
    fail_reserve = 1;
    start_slot(0, AREA);
    assert(reserves == 1 && !slots && !effects.slots[AREA]);
    reset();
    fail_slot = 1;
    start_slot(0, AREA);
    assert(reserves == 1 && slots == 1 && !effects.slots[AREA] && !pickups);
    reset();
    areas[AREA] = 0;
    start_slot(0, AREA);
    assert(effects.slots[AREA] == &slot && reserves == 1 && !pickups);
}

static void test_pickups(void)
{
    /* the reserve_task_id stub fails the third reservation, so that pickup
     * starts no task. health and graffiti spawns with disabled set take no
     * reservation. spray cans ignore disabled */
    reset();
    fail_reserve = 3;
#if EFFECT_ID != TASK_SPRAY_CANS
    entries[1].disabled = 1;
#endif
    start_slot(0, AREA);
    assert(slots == 1 && effects.slots[AREA] == &slot);
#if EFFECT_ID == TASK_SPRAY_CANS
    assert(reserves == 5 && pickups == 3);
    assert(seen[0] == &entries[0] && seen[1] == &entries[2] &&
           seen[2] == &entries[3]);
#else
    assert(reserves == 4 && pickups == 2);
    assert(seen[0] == &entries[0] && seen[1] == &entries[3]);
#endif

    /* with replace set, the reserve_task_id stub swaps effects.slots[AREA]
     * to replacement on the second reservation, the first pickup's. it also
     * swaps list[0] to entries[4]. every pickup then goes under replacement.
     * a spray can reads *list after its reservation, so it gets entries[4].
     * the other pickups read spawn before it, so they get entries[0] */
    reset();
    replace = 1;
    start_slot(0, AREA);
    assert(pickups == 4 && seen[1] == &entries[1]);
    assert(seen[0] == &entries[EFFECT_ID == TASK_SPRAY_CANS ? 4 : 0]);
}

int main(void)
{
    test_guards();
    test_slot_creation();
    test_pickups();
    return 0;
}
