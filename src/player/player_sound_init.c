#include "player/player_sound.h"
#include "system/member_offset.h"

/* store value in task->effect. CodeWarrior's arm spells the store out as an
 * indexed MOV.L. effect's offset goes in R0, and value in R2 */
static inline void store_effect(register PlayerSound *task,
                                register SoundEffect *value)
{
#ifdef __MWERKS__
    register int offset = MEMBER_OFFSET(PlayerSound, effect);
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV value, R2
        MOV.L R2, @(R0,task)
    }
/* clang-format on */
#else
    task->effect = value;
#endif
}

void init_player_sound(PlayerSound *task, void *arg)
{
    Player *player = (Player *)task->task.parent;
    unsigned code = (unsigned)(unsigned long)arg;
    SoundEffect *effect = play_effect(0, &task->task, &player->effect_position,
                                      code >> 16, (unsigned short)code, -1);
    store_effect(task, effect);
}

void init_player_voice(PlayerSound *task, void *arg)
{
    Player *player = (Player *)task->task.parent;
    unsigned code = (unsigned)(unsigned long)arg;
    SoundEffect *effect = play_effect(0, &task->task, &player->voice_position,
                                      code >> 16, (unsigned short)code, -1);
    store_effect(task, effect);
}

void init_grind_loop(PlayerSound *task, void *arg)
{
    Player *player = (Player *)task->task.parent;
    unsigned code = (unsigned)(unsigned long)arg;
    SoundEffect *effect = play_effect(0, &task->task, &player->effect_position,
                                      code >> 16, (unsigned short)code, -1);
    store_effect(task, effect);
}

void init_spray_loop(PlayerSound *task, void *arg)
{
    Player *player = (Player *)task->task.parent;
    unsigned code = (unsigned)(unsigned long)arg;
    SoundEffect *effect = play_effect(0, &task->task, &player->effect_position,
                                      code >> 16, (unsigned short)code, -1);
    store_effect(task, effect);
}

void init_stage_shot(PlayerSound *task, void *arg)
{
    Player *player = (Player *)task->task.parent;
    SoundEffect *effect = play_effect(0, &task->task, &player->effect_position,
                                      BANK_STAGE_SHOT, (int)(long)arg, -1);
    store_effect(task, effect);
}
