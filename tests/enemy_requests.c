#include <assert.h>
#include <stdint.h>
#include "enemy/enemy_loader.h"
#include "stages/stage_targets.h"

EnemyBank *enemy_banks[ENEMY_BANK_COUNT];
EnemySlot enemy_slots[ENEMY_SLOT_COUNT];
static EnemyBank banks[ENEMY_BANK_COUNT];
static Task parent;
static EnemyGroup group;
static TargetState target;
static TextureList target_textures;
static EnemyTask children[2];
static EnemySpawn wave[] = {{.type = ENEMY_POLICE_CAR_SQUAD},
                            {.type = ENEMY_RIOT_CAR_SQUAD},
                            {.type = UINT32_MAX}};
static int spawned;
static uintptr_t requests[4];
static unsigned count, touched;

void init_enemy_loader(Task *task, void *arg)
{
    assert(0);
}
void update_enemy_loader(Task *task)
{
    assert(0);
}
void destroy_enemy_loader(Task *task)
{
    assert(0);
}
void init_group_enemy(Task *task, void *arg)
{
    assert(0);
}
void update_group_enemy(Task *task)
{
    assert(0);
}
void destroy_group_enemy(Task *task)
{
    assert(0);
}
int allocate_effect_id(void)
{
    return 2001;
}
void touch_enemy_slot(unsigned slot)
{
    touched = slot;
}

Task *create_task_with_arg(Task *owner, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(id == 2001 && !draw);
    if (update == update_group_enemy) {
        Task *task;
        assert(owner == &group.task && size == sizeof(EnemyTask) && !flags);
        assert(init == init_group_enemy && destroy == destroy_group_enemy);
        assert(spawned < 2 && arg == &wave[spawned]);
        task = &children[spawned++].task;
        task->parent = owner;
        if (owner->child) {
            owner->child->next = task;
            task->prev = owner->child;
        } else {
            owner->child = task;
        }
        return task;
    }
    assert(owner == (group.spawns ? &group.task : &parent) &&
           size == sizeof(EnemyLoader));
    assert(update == update_enemy_loader && init == init_enemy_loader);
    assert(destroy == destroy_enemy_loader);
    assert(flags == (TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY));
    assert(count < 4);
    requests[count++] = (uintptr_t)arg;
    return 0;
}

#ifdef NONMATCHING
int enemy_bank_refs[ENEMY_BANK_COUNT];
int enemy_controller;
static EnemyLoader controller;

Task *create_task(Task *owner, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(owner == &parent && size == sizeof(controller));
    assert(update == update_enemy_controller && !draw);
    assert(init == init_enemy_controller &&
           destroy == destroy_enemy_controller);
    init(&controller.task);
    return &controller.task;
}

void free_effect_id(unsigned id)
{
}
int enemy_sound_channels[ENEMY_SOUND_CHANNELS];
void sound_transition(int bank, int value)
{
    assert(0);
}
Task *find_task(int id)
{
    return 0;
}
void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

/* only the port has the guards this checks. a slot becomes
 * ENEMY_SLOT_UNUSED once no type retains its bank. a last release marks the
 * bank's slot ENEMY_SLOT_UNUSED only if that slot still holds the bank. a bank
 * or slot out of range is skipped */
static void check_residency(void)
{
    create_enemy_controller(&parent);
    assert(enemy_controller && !controller.state);
    destroy_enemy_controller(&controller.task);
    assert(!enemy_controller);
    enemy_slots[0].type = ENEMY_POLICE;
    enemy_slots[1].type = ENEMY_PATROL_CAR;
    enemy_slots[2].type = 255;
    enemy_slots[3].type = ENEMY_DOG;
    retain_enemy_bank(ENEMY_POLICE_CAR_SQUAD);
    retain_enemy_bank(ENEMY_RIOT_CAR_SQUAD);
    assert(enemy_bank_refs[ENEMY_PATROL_CAR] == 2);
    release_unused_enemy_slots();
    assert(enemy_slots[3].state == ENEMY_SLOT_UNUSED);
    release_enemy_bank(ENEMY_POLICE_CAR_SQUAD);
    assert(enemy_slots[0].state == ENEMY_SLOT_UNUSED);
    assert(enemy_slots[1].state == ENEMY_SLOT_ACTIVE);
    banks[ENEMY_RIOT_POLICE].slot = -1;
    release_enemy_bank(ENEMY_RIOT_CAR_SQUAD);
    assert(!enemy_bank_refs[ENEMY_PATROL_CAR] &&
           !enemy_bank_refs[ENEMY_RIOT_POLICE]);
    assert(enemy_slots[1].state == ENEMY_SLOT_UNUSED);
    assert(enemy_bank_slot(ENEMY_BANK_COUNT) == -1);
    banks[ENEMY_POLICE].slot = 1;
    enemy_slots[1].state = ENEMY_SLOT_ACTIVE;
    retain_enemy_bank(ENEMY_POLICE);
    release_enemy_bank(ENEMY_POLICE);
    assert(enemy_slots[1].state == ENEMY_SLOT_ACTIVE);
    release_enemy_bank(ENEMY_POLICE);
    assert(!enemy_bank_refs[ENEMY_POLICE]);
}
#endif

int main(void)
{
    unsigned i;
    for (i = 0; i < ENEMY_BANK_COUNT; ++i) {
        enemy_banks[i] = &banks[i];
    }

    /* ENEMY_POLICE_CAR_SQUAD needs the ENEMY_POLICE and ENEMY_PATROL_CAR
     * banks, and ENEMY_RIOT_CAR_SQUAD the ENEMY_RIOT_POLICE and
     * ENEMY_PATROL_CAR banks. the second request then loads only
     * ENEMY_RIOT_POLICE's. a bank already requested or reading loads nothing.
     * ENEMY_CHAIN needs no bank, and ENEMY_TYPE_COUNT is past the last type */
    request_enemy_bank(&parent, ENEMY_POLICE_CAR_SQUAD);
    assert(count == 2 && requests[0] == ENEMY_POLICE &&
           requests[1] == ENEMY_PATROL_CAR);
    assert(banks[ENEMY_POLICE].state == ENEMY_REQUESTED &&
           banks[ENEMY_PATROL_CAR].state == ENEMY_REQUESTED);
    request_enemy_bank(&parent, ENEMY_RIOT_CAR_SQUAD);
    assert(count == 3 && requests[2] == ENEMY_RIOT_POLICE &&
           banks[ENEMY_RIOT_POLICE].state == ENEMY_REQUESTED);
    request_enemy_bank(&parent, ENEMY_POLICE_CAR_SQUAD);
    request_enemy_bank(&parent, ENEMY_POLICE);
    banks[ENEMY_RIOT_POLICE].state = ENEMY_READING;
    request_enemy_bank(&parent, ENEMY_RIOT_POLICE);
    request_enemy_bank(&parent, ENEMY_CHAIN);
    request_enemy_bank(&parent, ENEMY_TYPE_COUNT);
    assert(count == 3);

    /* a ready bank marks its slot active and touches it instead of loading.
     * in the port, one without a resident slot does neither */
    banks[ENEMY_DOG].state = ENEMY_READY;
#ifdef NONMATCHING
    banks[ENEMY_DOG].slot = -1;
    request_enemy_bank(&parent, ENEMY_DOG);
    assert(!touched);
#endif
    banks[ENEMY_DOG].slot = 3;
    request_enemy_bank(&parent, ENEMY_DOG);
    assert(touched == 3 && enemy_slots[3].state == ENEMY_SLOT_ACTIVE &&
           count == 3);
    /* a state past ENEMY_READY loads the bank again */
    banks[ENEMY_DOG].state = 255;
    request_enemy_bank(&parent, ENEMY_DOG);
    assert(count == 4 && requests[3] == ENEMY_DOG);

    /* only the first spawn's type picks the banks, here ENEMY_POLICE and
     * ENEMY_PATROL_CAR. the group requests one missing bank a tick, and it
     * spawns its children once both banks are ready */
    group.spawns = wave;
    count = 0;
    banks[ENEMY_POLICE].state = banks[ENEMY_PATROL_CAR].state = ENEMY_UNLOADED;
    banks[ENEMY_POLICE].slot = 0;
    banks[ENEMY_PATROL_CAR].slot = 1;
    update_enemy_group(&group.task);
    assert(count == 1 && requests[0] == ENEMY_POLICE &&
           banks[ENEMY_POLICE].state == ENEMY_REQUESTED);
    update_enemy_group(&group.task);
    assert(count == 1 && !spawned);
    banks[ENEMY_POLICE].state = ENEMY_READY;
    update_enemy_group(&group.task);
    assert(count == 2 && requests[1] == ENEMY_PATROL_CAR &&
           banks[ENEMY_PATROL_CAR].state == ENEMY_REQUESTED);
    banks[ENEMY_PATROL_CAR].state = ENEMY_READING;
    update_enemy_group(&group.task);
    assert(count == 2 && !spawned && enemy_slots[0].state == ENEMY_SLOT_EMPTY &&
           enemy_slots[1].state == ENEMY_SLOT_EMPTY);
    banks[ENEMY_PATROL_CAR].state = ENEMY_READY;
#ifdef NONMATCHING
    banks[ENEMY_PATROL_CAR].slot = -1;
    update_enemy_group(&group.task);
    assert(!spawned && enemy_slots[0].state == ENEMY_SLOT_EMPTY);
    banks[ENEMY_PATROL_CAR].slot = 1;
#endif
    update_enemy_group(&group.task);
    assert(enemy_slots[0].state == ENEMY_SLOT_ACTIVE &&
           enemy_slots[1].state == ENEMY_SLOT_ACTIVE);
    assert(spawned == 2 && group.state == ENEMY_GROUP_ACTIVE);

    group.target = &target;
    group.target_textures = &target_textures;
    /* an active group gives its target only to its first child. once that
     * child goes, the child after it takes the target */
    update_enemy_group(&group.task);
    assert(spawned == 2 && children[0].group_target == &target &&
           children[0].target_textures == &target_textures);
    assert(!children[1].group_target && !children[1].target_textures);
    group.task.child = children[0].task.next;
    children[1].task.prev = 0;
    update_enemy_group(&group.task);
    assert(children[1].group_target == &target &&
           children[1].target_textures == &target_textures);
    group.task.child = 0;
    update_enemy_group(&group.task);
    assert(group.flags == (ENEMY_GROUP_SIGNAL | ENEMY_GROUP_EMPTY) &&
           spawned == 2);
#ifdef NONMATCHING
    check_residency();
#endif
    return 0;
}
