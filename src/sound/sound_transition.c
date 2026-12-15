#include "task/transition_private.h"
#include "sound/playback.h"

/* load sound_loads[value] through a transition task under the HUD, and do
 * nothing without the HUD. no transition may be running, since register_task
 * never returns for a second TASK_TRANSITION. a bank from BANK_ENEMY_1 to
 * BANK_ENEMY_4 loads the entry into DRIVER_BANK_ENEMY_1 to
 * DRIVER_BANK_ENEMY_4. any other bank loads it into its own driver bank */
void sound_transition(int bank, int value)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    TransitionStep script[] = {{LOAD_SOUND, 0}, {TRANSITION_END, 0}};
    Transition *transition;

    if (parent) {
        script[0].value = value;
        transition = (Transition *)create_task_with_arg(
            parent, transition_update, transition_draw, transition_init,
            transition_destroy, sizeof(Transition), TASK_TRANSITION, script,
            TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
        switch (bank) {
        case BANK_ENEMY_1:
            transition->bank_slot = DRIVER_BANK_ENEMY_1;
            transition->override_bank = 1;
            break;
        case BANK_ENEMY_2:
            transition->bank_slot = DRIVER_BANK_ENEMY_2;
            transition->override_bank = 1;
            break;
        case BANK_ENEMY_3:
            transition->bank_slot = DRIVER_BANK_ENEMY_3;
            transition->override_bank = 1;
            break;
        case BANK_ENEMY_4:
            transition->bank_slot = DRIVER_BANK_ENEMY_4;
            transition->override_bank = 1;
            break;
        }
    }
}
