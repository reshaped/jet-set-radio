/* a loader takes one bank from ENEMY_REQUESTED to ENEMY_READY. its read and
 * its sound load each run as a task with the id TASK_TRANSITION. one task at
 * a time can have that id, so each later step waits until none does */
#include "enemy/enemy_loader.h"

enum LoaderStep { LOADER_ASSIGN, LOADER_READ, LOADER_REBASE, LOADER_FINISH };

void init_enemy_loader(Task *task, void *arg)
{
    EnemyLoader *loader = (EnemyLoader *)task;
    unsigned type = (unsigned long)arg;

    loader->state = LOADER_ASSIGN;
    enemy_banks[type]->state = ENEMY_REQUESTED;
    loader->type = type;
    loader->images_adjusted = 0;
}

void destroy_enemy_loader(Task *task)
{
    EnemyLoader *loader = (EnemyLoader *)task;
    TextureBinding *textures;
    void **images;
    unsigned i;

    free_effect_id(task->id);
    if (loader->images_adjusted) {
        for (textures = enemy_loads[loader->type]->textures.bindings;
             textures->list; textures++) {
            images = textures->images;
            for (i = 0; i < textures->list->count; i++, images++) {
                *images = (unsigned char *)*images - loader->offset;
            }
        }
    }
    /* @bug a loader destroyed before assign_enemy_slot succeeds still has
     * slot 0, from its zeroed task. if slot 0 is ENEMY_SLOT_LOADING for
     * another loader, the original empties it. the port empties a slot only
     * once this loader has one, below ENEMY_RESIDENT_SLOTS */
#ifdef NONMATCHING
    if (loader->state > LOADER_ASSIGN && loader->slot < ENEMY_RESIDENT_SLOTS &&
        enemy_slots[loader->slot].state == ENEMY_SLOT_LOADING) {
        enemy_slots[loader->slot].state = ENEMY_SLOT_EMPTY;
    }
#else
    if (enemy_slots[loader->slot].state == ENEMY_SLOT_LOADING) {
        enemy_slots[loader->slot].state = ENEMY_SLOT_EMPTY;
    }
#endif
    if ((enemy_banks[loader->type]->state & 0xff) != ENEMY_READY) {
        enemy_banks[loader->type]->state = ENEMY_UNLOADED;
    }
}

void update_enemy_loader(Task *task)
{
    EnemyLoader *loader = (EnemyLoader *)task;

    switch (loader->state) {
    case LOADER_ASSIGN:
        if (!assign_enemy_slot(loader)) {
            return;
        }
        enemy_slots[loader->slot].state = ENEMY_SLOT_LOADING;
        loader->state++;
        /* fall through */
    case LOADER_READ:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        create_task_with_arg(
            task, transition_update, transition_draw, transition_single_init,
            transition_destroy, sizeof(Transition), TASK_TRANSITION,
            (void *)(unsigned long)loader->type,
            TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
        enemy_banks[loader->type]->state = ENEMY_READING;
        loader->state++;
        /* fall through */
    case LOADER_REBASE:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        enemy_banks[loader->type]->previous_slot =
            enemy_banks[loader->type]->slot;
        enemy_banks[loader->type]->slot = loader->slot;
        enemy_rebase[loader->type](loader->old_offset, loader->offset);
        if (enemy_sound_channels[loader->type] >= 0) {
            sound_transition(ENEMY_SOUND_BANK + loader->slot,
                             enemy_sound_channels[loader->type]);
        }
        loader->state++;
        /* fall through */
    case LOADER_FINISH:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        enemy_banks[loader->type]->state = ENEMY_READY;
        enemy_slots[loader->slot].state = ENEMY_SLOT_ACTIVE;
        delete_task(task);
        loader->state++;
        break;
    }
}
