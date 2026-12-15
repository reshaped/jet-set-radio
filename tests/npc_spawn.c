#include <assert.h>
#include "enemy/pedestrians/npc_route.h"

#define FIRST_EFFECT_ID 100

RouteNpc *npc_slots[NPC_SLOTS];
static Task owner;
static RootTask group;
static RouteNpc route;
static int stage, count, next_id;
/* an entry whose motion is 25 or more spawns nothing. a model of 76 or more
 * stops the walk, before the 255 that closes the table. models 43 and 44
 * spawn with the alternate callbacks */
static RoutePlacement entries[] = {{.model = 0, .motion = 24},
                                   {.model = 1, .motion = 25},
                                   {.model = 43},
                                   {.model = 44},
                                   {.model = 75},
                                   {.model = 76},
                                   {.model = 1},
                                   {.model = 255}};

int stage_group(void)
{
    return stage;
}
int allocate_effect_id(void)
{
    return next_id++;
}
void init_crowd_a(Task *task, void *arg)
{
}
void init_crowd_b(Task *task, void *arg)
{
}
void init_crowd_c(Task *task, void *arg)
{
}
void init_crowd_e(Task *task, void *arg)
{
}
void update_npc_group(Task *task)
{
}
void draw_npc_group(Task *task)
{
}
void destroy_npc_group(Task *task)
{
}
void update_npc(Task *task)
{
}
void draw_npc(Task *task)
{
}
void update_alt_npc(Task *task)
{
}
void draw_alt_npc(Task *task)
{
}
void destroy_npc(Task *task)
{
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &owner && !flags && !init && id == FIRST_EFFECT_ID &&
           size == sizeof(group));
    assert(update == update_npc_group && draw == draw_npc_group &&
           destroy == destroy_npc_group);
    return &group.task;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    static const int spawned[] = {0, 2, 3, 4};
    static const TaskInit initializers[] = {
        [STAGE_SHIBUYA] = init_crowd_a,      [STAGE_KOGANE] = init_crowd_b,
        [STAGE_BENTEN] = init_crowd_c,       [STAGE_BANTAM] = init_crowd_e,
        [STAGE_GRIND_SQUARE] = init_crowd_e,
    };
    int alternate = count == 1 || count == 2;
    assert(count < 4 && id == FIRST_EFFECT_ID + 1 + count &&
           arg == &entries[spawned[count]]);
    assert(parent == &group.task && !flags && destroy == destroy_npc &&
           size == sizeof(route));
    assert(init == initializers[stage]);
    assert(update == (alternate ? update_alt_npc : update_npc));
    assert(draw == (alternate ? draw_alt_npc : draw_npc));
    ++count;
    return &route.task;
}

int main(void)
{
    int i;
    for (stage = 0; stage <= 5; ++stage) {
        if (stage == 3) {
            continue;
        }
        for (i = 0; i < NPC_SLOTS; ++i) {
            npc_slots[i] = &route;
        }
        group.counter = 1;
        next_id = FIRST_EFFECT_ID;
        count = 0;
        assert(create_npc_group(&owner, entries) == &group.task);
        assert(!group.counter && count == 4 && next_id == FIRST_EFFECT_ID + 5);
        for (i = 0; i < NPC_SLOTS; ++i) {
            assert(!npc_slots[i]);
        }
    }
    count = 0;
    next_id = FIRST_EFFECT_ID;
    stage = STAGE_BENTEN;
    assert(create_npc_group(&owner, &entries[7]) == &group.task);
    assert(!count && next_id == FIRST_EFFECT_ID + 1);
    return 0;
}
