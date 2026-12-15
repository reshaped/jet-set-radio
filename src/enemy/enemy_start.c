#pragma opt_common_subs off
#include "enemy/enemy_loader.h"
#include "enemy/enemy_tracking.h"
#include "task/factories.h"

EnemyLink *enemy_lists[ENEMY_TYPE_COUNT];
int enemy_bank_refs[ENEMY_BANK_COUNT];

void start_stage_enemies(void)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    unsigned i;

    if (!find_task(TASK_ENEMY_TRACKING)) {
        create_task(parent, update_enemy_tracking, draw_enemy_tracking,
                    init_enemy_tracking, destroy_enemy_tracking, sizeof(Task),
                    TASK_ENEMY_TRACKING, 0);
    }
    create_enemy_sound_task(parent);
    for (i = 0; i < ENEMY_BANK_COUNT; i++) {
        enemy_lists[i] = 0;
        enemy_banks[i]->state = ENEMY_UNLOADED;
        enemy_bank_refs[i] = 0;
    }
#ifdef NONMATCHING
    for (; i < ENEMY_TYPE_COUNT; ++i) {
        enemy_lists[i] = 0;
    }
#endif
    enemy_slots[0].state = ENEMY_SLOT_EMPTY;
    enemy_slots[1].state = ENEMY_SLOT_EMPTY;
    enemy_slots[2].state = ENEMY_SLOT_EMPTY;
    enemy_slots[3].state = ENEMY_SLOT_EMPTY;
    reset_effect_ids();
    enemy_triggers = 0;
}

void prepare_enemy_regions(void)
{
}
