/* the final stage loads the Rokkaku and final sound banks into the first two
 * enemy sound slots. each load waits for the transition task to be free */
#include "enemy/enemy_tracking.h"
#include "enemy/enemy_loader.h"

enum ControllerStep { LOAD_ROKKAKU, LOAD_FINAL, WAIT_FOR_SOUND };

void init_enemy_controller(Task *task)
{
    EnemyLoader *loader = (EnemyLoader *)task;

    loader->state = LOAD_ROKKAKU;
    enemy_controller = 1;
}

void destroy_enemy_controller(Task *task)
{
    free_effect_id(task->id);
    enemy_controller = 0;
}

void update_enemy_controller(Task *task)
{
    EnemyLoader *loader = (EnemyLoader *)task;

    switch (loader->state) {
    case LOAD_ROKKAKU:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        if (enemy_sound_channels[ENEMY_SOUND_ROKKAKU] >= 0) {
            sound_transition(ENEMY_SOUND_BANK,
                             enemy_sound_channels[ENEMY_SOUND_ROKKAKU]);
        }
        loader->state++;
        /* fall through */
    case LOAD_FINAL:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        if (enemy_sound_channels[ENEMY_SOUND_FINAL] >= 0) {
            sound_transition(ENEMY_SOUND_BANK + 1,
                             enemy_sound_channels[ENEMY_SOUND_FINAL]);
        }
        loader->state++;
        /* fall through */
    case WAIT_FOR_SOUND:
        if (find_task(TASK_TRANSITION)) {
            return;
        }
        delete_task(task);
        loader->state++;
        break;
    }
}
