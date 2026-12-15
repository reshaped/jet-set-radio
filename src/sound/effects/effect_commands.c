#pragma opt_common_subs off
#include "sound/effect_commands.h"
#include "sound/effect_banks.h"

void queue_effect(SoundEffect *effect)
{
    if (effect_uses_queue(effect)) {
        create_command(&effect->task, execute_effect_command,
                       init_effect_command, destroy_effect_command,
                       sizeof(EffectCommand));
    }
}

void check_effects_task(SoundEffect *effect)
{
    find_task(EFFECTS_TASK);
}

void adjust_effect_volume(SoundEffect *effect, int *ceiling)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    switch (effect->bank) {
    case BANK_STAGE_SHOT:
        switch (effect->sound) {
        case 18:
            *ceiling -= 50;
            break;
        }
        break;
    case BANK_STAGE_MIDI:
        switch (effect->sound) {
        case 4:
            *ceiling -= 50;
            break;
        }
        break;
    }
    if (effects->source == LISTENER_PLAYER && !effect->bypass_preset) {
        if (sound->preset == SOUND_PRESETS - 1) {
            *ceiling = -127;
        } else if (*ceiling < -40) {
            *ceiling = -40;
        }
    }
}

void adjust_effect_pan(SoundEffect *effect)
{
    switch (effect->bank) {
    case BANK_SKATER:
        switch (effect->sound) {
        case SKATER_SPRAY_LOOP:
            effect->pan = 0;
            break;
        }
        break;
    }
}

void set_port_protection(SoundEffect *effect)
{
    int flag = 0;
    switch (effect->bank) {
    case BANK_SYSTEM:
        switch (effect->sound) {
        case 12:
        case 13:
        case 15:
            flag = 1;
            break;
        }
        break;
    case BANK_GARAGE:
    case BANK_GARAGE_SKATER:
    case BANK_GARAGE_CHALLENGE:
        break;
    case BANK_SKATER:
        switch (effect->sound) {
        case SKATER_SPRAY_LOOP:
            flag = 1;
            break;
        }
        break;
    case BANK_RIVAL:
        switch (effect->sound) {
        case SKATER_SPRAY_LOOP:
            flag = 1;
            break;
        }
        break;
    case BANK_SKATER_VOICE:
    case BANK_PLAYBACK_VOICE:
    case BANK_RIVAL_VOICE_1:
    case BANK_RIVAL_VOICE_2:
    case BANK_RIVAL_VOICE_3:
    case BANK_ENEMY_1:
    case BANK_ENEMY_2:
    case BANK_ENEMY_3:
    case BANK_ENEMY_4:
    case BANK_ENEMY_MIDI:
    case BANK_STAGE_SHOT:
    case BANK_STAGE_MIDI:
    case BANK_STAGE_VOICE:
        break;
    }
    effect->protect_port = flag;
}

int effect_uses_queue(SoundEffect *effect)
{
    int use = 1;
    switch (effect->bank) {
    case BANK_SYSTEM:
        switch (effect->sound) {
        case 15:
            use = 0;
            break;
        }
        break;
    case BANK_GARAGE:
    case BANK_GARAGE_SKATER:
    case BANK_GARAGE_CHALLENGE:
        break;
    case BANK_SKATER:
        switch (effect->sound) {
        case 11:
            use = 0;
            break;
        }
        break;
    case BANK_RIVAL:
        use = 0;
        break;
    case BANK_SKATER_VOICE:
    case BANK_PLAYBACK_VOICE:
    case BANK_RIVAL_VOICE_1:
    case BANK_RIVAL_VOICE_2:
    case BANK_RIVAL_VOICE_3:
        break;
    case BANK_ENEMY_MIDI:
        switch (effect->sound) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            use = 0;
            break;
        }
        break;
    case BANK_ENEMY_1:
    case BANK_ENEMY_2:
    case BANK_ENEMY_3:
    case BANK_ENEMY_4:
        switch (effect->channel) {
        case CHANNEL_BOMB:
        case CHANNEL_FIRE:
        case CHANNEL_HELICOPTER:
        case CHANNEL_RIOT_POLICE:
        case CHANNEL_LOVE_1:
        case CHANNEL_LOVE_2:
        case CHANNEL_LOVE_3:
        case CHANNEL_NOIZ_1:
        case CHANNEL_NOIZ_2:
        case CHANNEL_NOIZ_3:
        case CHANNEL_ONISHIMA:
        case CHANNEL_POISON_1:
        case CHANNEL_POISON_2:
        case CHANNEL_POISON_3:
        case CHANNEL_POLICE:
        case CHANNEL_PARACHUTIST:
        case CHANNEL_ROCKET:
        case CHANNEL_SNIPER:
        case CHANNEL_ZAKO:
            use = 0;
            break;
        }
        break;
    }
    return use;
}
