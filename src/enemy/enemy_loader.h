#ifndef JGR_ENEMY_LOADER_H
#define JGR_ENEMY_LOADER_H

#include "enemy/enemy_group.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "task/transition_private.h"

/* BANK_ENEMY_1, the EffectBank that resident slot 0's sounds load into. slot
 * n's load into ENEMY_SOUND_BANK + n */
enum { ENEMY_SOUND_BANK = 11 };

/* a loader's task. the controller's task has the same type and uses state
 * alone */
typedef struct {
    Task task;
    int state;
    unsigned type, slot;
    /* old_offset is where the bank's previous slot starts in enemy_buffer, or
     * zero when it had none. offset is where its new slot starts */
    unsigned old_offset, offset;
    /* set while the type's texture image pointers have offset added */
    int images_adjusted;
} EnemyLoader;

/* start the task that loads the Rokkaku and final sound banks, unless one is
 * alive. the task deletes itself once both loads are over */
void create_enemy_controller(Task *parent);
void init_enemy_controller(Task *task);
void destroy_enemy_controller(Task *task);
void update_enemy_controller(Task *task);

/* the callbacks of the task request_enemy_bank creates for a bank. init's
 * arg is the bank's type. a loader destroyed before it finishes leaves its
 * bank ENEMY_UNLOADED and the slot it was loading ENEMY_SLOT_EMPTY */
void init_enemy_loader(Task *, void *);
void destroy_enemy_loader(Task *);
void update_enemy_loader(Task *);

/* give loader the first resident slot in enemy_slot_order that is empty or
 * unused, then touch it with touch_enemy_slot. an unused slot's bank becomes
 * ENEMY_UNLOADED. assign_enemy_slot points the reads of enemy_loads[type] into
 * the slot. it returns 1, or zero while every resident slot is loading or
 * active */
int assign_enemy_slot(EnemyLoader *loader);
void sound_transition(int bank, int value);

#endif
