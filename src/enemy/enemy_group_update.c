/* a loading group waits for the banks of its first spawn's type, then creates
 * one enemy a spawn. a group past loading sets ENEMY_GROUP_EMPTY when its last
 * enemy has gone */
#include "enemy/waypoint.h"
#include "enemy/enemy_loader.h"
#include "system/byte.h"

#ifdef __MWERKS__
/* clang-format off */
#define BANK_TEST_BYTE(dst, value) asm { EXTU.B value, dst }
/* clang-format on */
#else
#define BANK_TEST_BYTE(dst, value) ((dst) = (unsigned char)(value))
#endif

#ifdef NONMATCHING
static int require_bank(Task *task, unsigned id, EnemyBank **result)
{
    EnemyBank *bank = enemy_banks[id];
    *result = bank;
    if (!bank->state) {
        request_enemy_bank(task, id);
        bank->state = ENEMY_REQUESTED;
    }
    return bank->state == ENEMY_READY &&
           (unsigned)bank->slot < ENEMY_RESIDENT_SLOTS;
}
#define REQUIRE_BANK(id, result)                                               \
    do {                                                                       \
        if (!require_bank(task, id, &result))                                  \
            return;                                                            \
    } while (0)
#else
#define CHECK_BANK(id, after_call, result)                                     \
    do {                                                                       \
        result = enemy_banks[id];                                              \
        LOAD_U8_INTO(state, result);                                           \
        BANK_TEST_BYTE(test, state);                                           \
        if (!test) {                                                           \
            request_enemy_bank(task, id);                                      \
            enemy_banks[after_call]->state = ENEMY_REQUESTED;                  \
            return;                                                            \
        } else if ((unsigned char)(state - ENEMY_REQUESTED) <=                 \
                   ENEMY_READING - ENEMY_REQUESTED)                            \
            return;                                                            \
    } while (0)
#define REQUIRE_BANK(id, result) CHECK_BANK(id, id, result)
#endif
#define ACTIVATE_BANK(b) enemy_slots[b->slot].state = ENEMY_SLOT_ACTIVE

void update_enemy_group(Task *task)
{
#ifndef NONMATCHING
    register int test;
    register int state;
#endif
    EnemyGroup *group = (EnemyGroup *)task;
    EnemyTask *child;
    EnemySpawn *entry;
    int size;
    unsigned end;
    unsigned type;
#ifdef NONMATCHING
    EnemyBank *bank, *next;
#else
    register EnemyBank *bank, *next;
#endif

    if (group->state == ENEMY_GROUP_ACTIVE && group->target) {
        child = (EnemyTask *)task->child;
        if (child && !child->group_target) {
            child->group_target = group->target;
            child->target_textures = group->target_textures;
        }
    }
    if (group->state >= ENEMY_GROUP_ACTIVE) {
        if (!task->child) {
            group->flags |= ENEMY_GROUP_SIGNAL | ENEMY_GROUP_EMPTY;
        }
        return;
    }

#ifdef NONMATCHING
    if (!group->spawns || group->spawns->type == ~0U) {
        group->state = ENEMY_GROUP_ACTIVE;
        return;
    }
#endif
    type = group->spawns->type;
    switch (type) {
    default:
#ifdef NONMATCHING
        if (type >= ENEMY_BANK_COUNT) {
            group->state = ENEMY_GROUP_ACTIVE;
            return;
        }
        REQUIRE_BANK(type, bank);
#else
        CHECK_BANK(type, group->spawns->type, bank);
#endif
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_POLICE_CAR_SQUAD:
        REQUIRE_BANK(ENEMY_POLICE, bank);
        REQUIRE_BANK(ENEMY_PATROL_CAR, next);
        ACTIVATE_BANK(bank);
        ACTIVATE_BANK(next);
        break;
    case ENEMY_RIOT_CAR_SQUAD:
        REQUIRE_BANK(ENEMY_RIOT_POLICE, bank);
        REQUIRE_BANK(ENEMY_PATROL_CAR, next);
        ACTIVATE_BANK(bank);
        ACTIVATE_BANK(next);
        break;
    case ENEMY_PARACHUTIST_GROUP:
        REQUIRE_BANK(ENEMY_PARACHUTIST, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_KILLER_SEDAN_SQUAD:
        REQUIRE_BANK(ENEMY_KILLER, bank);
        REQUIRE_BANK(ENEMY_SEDAN, next);
        ACTIVATE_BANK(bank);
        ACTIVATE_BANK(next);
        break;
    case ENEMY_TANK_CONVOY:
        REQUIRE_BANK(ENEMY_TANK, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_BOMBER_ALT:
        REQUIRE_BANK(ENEMY_BOMBER, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_ROCKET_ALT:
        REQUIRE_BANK(ENEMY_ROCKET, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_FLAME_ALT:
        REQUIRE_BANK(ENEMY_FLAME, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_HEAVY_HELICOPTER_ALT:
        REQUIRE_BANK(ENEMY_HEAVY_HELICOPTER, bank);
        ACTIVATE_BANK(bank);
        break;
    case ENEMY_CHAIN:
        break;
    }

    entry = group->spawns;
    size = sizeof(EnemyTask);
    end = ~0U;
    for (; entry->type != end; ++entry) {
#ifdef NONMATCHING
        if (entry->type >= ENEMY_TYPE_COUNT) {
            continue;
        }
        switch (entry->type) {
        case ENEMY_PATROL_CAR:
        case ENEMY_POLICE_BIKE:
        case ENEMY_SEDAN:
            if (!entry->data || entry->count < 2) {
                continue;
            }
            break;
        case ENEMY_ROCKET:
        case ENEMY_TANK:
        case ENEMY_HELICOPTER:
        case ENEMY_HEAVY_HELICOPTER:
        case ENEMY_ROCKET_ALT:
        case ENEMY_HEAVY_HELICOPTER_ALT:
            if (!valid_enemy_route(entry->type, entry->data, entry->count)) {
                continue;
            }
            break;
        }
#endif
        create_task_with_arg(task, update_group_enemy, 0, init_group_enemy,
                             destroy_group_enemy, size, allocate_effect_id(),
                             entry, 0);
    }
    group->state = ENEMY_GROUP_ACTIVE;
}
