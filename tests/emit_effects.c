#include <assert.h>
#include "object/area_pickup.h"
/* area_effects.h picks its pickup kind by EFFECT_ID. this test uses only
 * EffectParent, which is the same for every kind */
#define EFFECT_ID TASK_SPRAY_CANS
#include "object/area_effects.h"

void emit_stage_effect(Vec3 *position, int kind);

static EffectParent effects;
static Task slot, replacement;
static Vec3 point;
static int area, kind, phase, has_parent, next_id;

int get_stage_area(void)
{
    assert(phase == 0);
    phase = 1;
    return area;
}

Task *find_task(int id)
{
    assert(phase == 1 &&
           id == (kind < 2 ? TASK_SPRAY_CANS : TASK_HEALTH_PICKUPS));
    phase = 2;
    return has_parent ? &effects.task : 0;
}

int reserve_task_id(unsigned first, unsigned last)
{
    assert(phase == 2 && first == TASK_SHARED_FIRST &&
           last == TASK_SHARED_LAST);
    phase = 3;
    /* emit_stage_effect copies the point before it reserves an id, so the
     * spawn keeps y = -2. it reads the area's slot after, so the
     * replacement becomes the parent */
    point.y = 40;
    effects.slots[area] = &replacement;
    return next_id;
}

void update_spray_can(SprayCan *t)
{
    (void)t;
}
void draw_spray_can(SprayCan *t)
{
    (void)t;
}
void init_transient_spray_can(SprayCan *t, SprayCanSpawn *arg)
{
    (void)t;
    (void)arg;
}
void destroy_spray_can(SprayCan *t)
{
    (void)t;
}
void update_item_pickup(AreaPickup *t)
{
    (void)t;
}
void draw_item_pickup(AreaPickup *t)
{
    (void)t;
}
void init_temporary_item(AreaPickup *t, HealthSpawn *arg)
{
    (void)t;
    (void)arg;
}
void destroy_item_pickup(AreaPickup *t)
{
    (void)t;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    Vec3 position;
    int variant;

    assert(phase == 3 && parent == &replacement && id == next_id && !flags);
    assert(arg && arg != &point);
    if (kind < 2) {
        SprayCanSpawn *spawn = arg;
        assert(size == sizeof(SprayCan));
        assert(init == (TaskInit)init_transient_spray_can &&
               destroy == (TaskCallback)destroy_spray_can);
        assert(update == (TaskCallback)update_spray_can &&
               draw == (TaskCallback)draw_spray_can);
        position = spawn->position;
        variant = spawn->variant;
    } else {
        HealthSpawn *spawn = arg;
        assert(size == sizeof(AreaPickup));
        assert(init == (TaskInit)init_temporary_item);
        assert(destroy == (TaskCallback)destroy_item_pickup);
        assert(update == (TaskCallback)update_item_pickup);
        assert(draw == (TaskCallback)draw_item_pickup);
        position = spawn->position;
        variant = spawn->variant;
    }
    assert(variant == (kind & 1));
    assert(position.x == 16 && position.y == -2 && position.z == 0.5F);
    phase = 4;
    return 0;
}

static void check(int camera_area, int parent, int active, int id,
                  int expected_phase)
{
    int i;
    phase = 0;
    area = camera_area;
    has_parent = parent;
    next_id = id;
    point = (Vec3){16, -2, 0.5F};
    for (i = 0; i < AREA_COUNT; ++i) {
        effects.slots[i] = i == area && active ? &slot : 0;
    }
    emit_stage_effect(&point, kind);
    assert(phase == expected_phase);
}

int main(void)
{
    for (kind = 0; kind <= 3; ++kind) {
        check(-1, 1, 1, 1701, 1);
        check(PASSAGE, 1, 1, 1701, 1);
        check(2, 0, 1, 1701, 2);
        check(3, 1, 0, 1701, 2);
        /* a reserved id of -1 means no shared id was free */
        check(1, 1, 1, -1, 3);
        check(0, 1, 1, TASK_SHARED_FIRST, 4);
        check(4, 1, 1, TASK_SHARED_LAST, 4);
    }
    return 0;
}
