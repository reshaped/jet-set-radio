#include "sound/effect_commands.h"
#include "task/pool.h"

#define EFFECT(task) ((SoundEffect *)(task))
#define COMMAND_DATA(command) (((EffectCommand *)(command))->data)

void init_effect_command(Task *task, Command *command)
{
    int i;
    unsigned char *p;
    EffectData *data;
    data = syMalloc(sizeof(EffectData));
    if (!data) {
        COMMAND_DATA(command) = data;
        return;
    }
    p = (unsigned char *)data;
    for (i = 0; i < sizeof(EffectData); i += 2) {
        p[0] = 0;
        p[1] = 0;
        p += 2;
    }
    COMMAND_DATA(command) = data;
    switch (EFFECT(task)->state) {
    case EFFECT_START:
        COMMAND_DATA(command)->action = COMMAND_START;
        break;
    case EFFECT_MIX:
        COMMAND_DATA(command)->action = COMMAND_MIX;
        break;
    case EFFECT_STOP:
    case EFFECT_FINISH:
        COMMAND_DATA(command)->action = COMMAND_STOP;
        break;
    case EFFECT_NEW:
    case EFFECT_IDLE:
    case EFFECT_SET_DISABLED:
    case EFFECT_CHANGE_SOURCE:
    case EFFECT_SET_PAUSE:
    case EFFECT_ACQUIRE_PORT:
        COMMAND_DATA(command)->action = COMMAND_IDLE;
        break;
    }
    COMMAND_DATA(command)->effect = EFFECT(task);
    COMMAND_DATA(command)->bank = EFFECT(task)->bank;
    COMMAND_DATA(command)->channel = EFFECT(task)->channel;
    COMMAND_DATA(command)->info = EFFECT(task)->info;
    COMMAND_DATA(command)->port_bank = EFFECT(task)->port_bank;
    COMMAND_DATA(command)->sound = EFFECT(task)->sound;
    COMMAND_DATA(command)->current = EFFECT(task)->current;
    COMMAND_DATA(command)->shot = EFFECT(task)->shot;
    COMMAND_DATA(command)->midi = EFFECT(task)->midi;
    COMMAND_DATA(command)->stream = EFFECT(task)->stream;
}

void destroy_effect_command(Command *command)
{
    EffectCommand *cmd = (EffectCommand *)command;
    if (cmd->data) {
        syFree(cmd->data);
    }
}

void execute_effect_command(Command *command)
{
    EffectCommand *cmd = (EffectCommand *)command;
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    if (!cmd->data) {
        return;
    }
    if (effects->paused != effects->previous_paused &&
        cmd->data->action == COMMAND_MIX) {
        if (cmd->data->info->play_limit == -1) {
            cmd->data->action = COMMAND_START;
        } else {
            return;
        }
    }
    switch (cmd->data->action) {
    case COMMAND_START:
        mix_effect_command(cmd);
        start_effect_command(cmd);
        break;
    case COMMAND_MIX:
        mix_effect_command(cmd);
        break;
    case COMMAND_STOP:
        stop_effect_command(cmd);
        break;
    case COMMAND_IDLE:
        idle_effect_command(cmd);
        break;
    }
}
