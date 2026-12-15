#include "enemy/enemy_loader.h"
#include "stages/stage_targets.h"
#include "system/byte.h"

static inline void request_missing_bank(Task *parent, unsigned id)
{
    if (!(enemy_banks[id]->state & 0xff)) {
        request_enemy_bank(parent, id);
        enemy_banks[id]->state = ENEMY_REQUESTED;
    }
}

void request_enemy_bank(Task *parent, unsigned type)
{
    EnemyBank *bank;
    unsigned char state;

    switch (type) {
    case ENEMY_RIOT_WIDE:
        request_missing_bank(parent, ENEMY_RIOT_POLICE);
        return;
    case ENEMY_POLICE_CAR_SQUAD:
        request_missing_bank(parent, ENEMY_POLICE);
        request_missing_bank(parent, ENEMY_PATROL_CAR);
        return;
    case ENEMY_RIOT_CAR_SQUAD:
        request_missing_bank(parent, ENEMY_RIOT_POLICE);
        request_missing_bank(parent, ENEMY_PATROL_CAR);
        return;
    case ENEMY_PARACHUTIST_GROUP:
        request_missing_bank(parent, ENEMY_PARACHUTIST);
        return;
    case ENEMY_KILLER_SEDAN_SQUAD:
        request_missing_bank(parent, ENEMY_KILLER);
        request_missing_bank(parent, ENEMY_SEDAN);
        return;
    case ENEMY_TANK_CONVOY:
        request_missing_bank(parent, ENEMY_TANK);
        return;
    case ENEMY_BOMBER_ALT:
        request_missing_bank(parent, ENEMY_BOMBER);
        return;
    case ENEMY_ROCKET_ALT:
        request_missing_bank(parent, ENEMY_ROCKET);
        return;
    case ENEMY_FLAME_ALT:
        request_missing_bank(parent, ENEMY_FLAME);
        return;
    case ENEMY_CHAIN:
        return;
    case ENEMY_HEAVY_HELICOPTER_ALT:
        request_missing_bank(parent, ENEMY_HEAVY_HELICOPTER);
        return;
    default:
        if (type >= ENEMY_BANK_COUNT) {
            return;
        }
        bank = enemy_banks[type];
        state = load_u8(&bank->state);
        if (state == ENEMY_READY) {
#ifdef NONMATCHING
            if ((unsigned)bank->slot >= ENEMY_RESIDENT_SLOTS) {
                return;
            }
#endif
            /* a ready bank's slot may be ENEMY_SLOT_UNUSED, which the next
             * loader could take. this claims it back */
            enemy_slots[bank->slot].state = ENEMY_SLOT_ACTIVE;
            touch_enemy_slot(bank->slot);
        } else if ((unsigned char)(state - ENEMY_REQUESTED) <=
                   ENEMY_READING - ENEMY_REQUESTED) {
            return;
        } else {
            create_task_with_arg(
                parent, update_enemy_loader, 0, init_enemy_loader,
                destroy_enemy_loader, sizeof(EnemyLoader), allocate_effect_id(),
                (void *)(unsigned long)type,
                TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
        }
        return;
    }
}
