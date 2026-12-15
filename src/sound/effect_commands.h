#ifndef JGR_EFFECT_COMMANDS_H
#define JGR_EFFECT_COMMANDS_H

#include "sound/playback.h"
#include "task/queue.h"

enum { COMMAND_START, COMMAND_MIX, COMMAND_STOP, COMMAND_IDLE };

/* a command's copy of its effect's fields, as init_effect_command takes them.
 * it leaves volume, pan and pitch 0 */
typedef struct {
    int reserved, action;
    /* the effect that queued the command. nothing reads it, since the effect
     * may be deleted before the command runs */
    SoundEffect *effect;
    int channel, bank, port_bank, sound;
    int volume, pan, pitch;
    EffectPosition current;
    AudioPort *shot, *midi;
    StreamPort *stream;
    PlaybackInfo *info;
    int reserved_tail;
} EffectData;

typedef struct {
    Command command;
    EffectData *data;
} EffectCommand;

/* a command runs only while queue_paused is set, when draw_frame plays the
 * history back. init_effect_command allocates its copy with syMalloc, and
 * destroy_effect_command frees it. without a copy the command does nothing.
 * while the effects task's paused differs from its previous value, a
 * COMMAND_MIX restarts a looping effect. any other COMMAND_MIX then does
 * nothing */
void init_effect_command(Task *task, Command *command);
void execute_effect_command(Command *command);
void destroy_effect_command(Command *command);

/* mix_effect_command does nothing unless the port plays or the command starts
 * it. for a range of -1 it sets the loudest volume and center pan */
void mix_effect_command(EffectCommand *cmd);
void start_effect_command(EffectCommand *cmd);
void stop_effect_command(EffectCommand *cmd);
void idle_effect_command(EffectCommand *cmd);

/* 1 while the command's port plays, 0 when it doesn't, and -1 for a null
 * info */
int effect_command_playing(EffectCommand *cmd);

/* attenuate_effect_bank and center_effect_pan do for a command what
 * adjust_effect_volume and adjust_effect_pan do for an effect. but
 * attenuate_effect_bank lowers *ceiling by 147, not 50. it doesn't raise it to
 * -40, or set -127 at the last preset */
void attenuate_effect_bank(EffectCommand *cmd, int *ceiling);
void center_effect_pan(EffectCommand *cmd);

/* measure the copy's position from the effects task's listener as it is now */
void measure_effect_position(EffectCommand *cmd);

#endif
