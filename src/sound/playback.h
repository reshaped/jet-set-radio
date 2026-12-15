#ifndef JGR_PLAYBACK_H
#define JGR_PLAYBACK_H

#include "sound/adx.h"
#include "sound/effects.h"

/* the logical banks play_effect takes. lookup_effect maps each to a driver bank
 * and a PlaybackInfo table */
enum EffectBank {
    BANK_SYSTEM = 0,
    BANK_GARAGE = 1,
    BANK_GARAGE_SKATER = 2,
    BANK_GARAGE_CHALLENGE = 3,
    BANK_SKATER = 4,
    BANK_RIVAL = 5,
    BANK_SKATER_VOICE = 6,
    BANK_PLAYBACK_VOICE = 7,
    BANK_RIVAL_VOICE_1 = 8,
    BANK_RIVAL_VOICE_2 = 9,
    BANK_RIVAL_VOICE_3 = 10,
    BANK_ENEMY_1 = 11,
    BANK_ENEMY_2 = 12,
    BANK_ENEMY_3 = 13,
    BANK_ENEMY_4 = 14,
    BANK_ENEMY_MIDI = 15,
    BANK_STAGE_SHOT = 16,
    BANK_STAGE_MIDI = 17,
    BANK_STAGE_VOICE = 18
};

/* the driver banks BANK_ENEMY_1 to BANK_ENEMY_4 play from, which
 * sound_transition loads */
enum {
    DRIVER_BANK_ENEMY_1 = 2,
    DRIVER_BANK_ENEMY_2 = 3,
    DRIVER_BANK_ENEMY_3 = 4,
    DRIVER_BANK_ENEMY_4 = 5
};

/* bits of PortStatus's flags, the library's SDD_PORT_FLG_PLAY and
 * SDD_PORT_FLG_PAUSE */
enum { PORT_FLAG_PLAY = 1, PORT_FLAG_PAUSE = 2 };
/* what poll_effect_status finds of an effect's port */
enum EffectPortStatus {
    PORT_UNASSIGNED,
    PORT_READY,
    PORT_PLAYING,
    PORT_PAUSED
};

/* SKATER_SPRAY_LOOP is the same sound in BANK_SKATER and in BANK_RIVAL.
 * set_port_protection protects its port in either bank, and adjust_effect_pan
 * centers it in BANK_SKATER */
enum { SKATER_SPRAY_LOOP = 0 };

enum EffectFormat { FORMAT_SHOT, FORMAT_MIDI, FORMAT_STREAM };

/* how an effect plays its sound */
typedef struct {
    int format, group; /* an EffectFormat and an EffectPortGroup */
    /* range is the distance in world units within which the effect starts and
     * is mixed. a range of -1 plays it anywhere, at its loudest and center pan.
     * the volume is loudest within near_ratio of range and quietest beyond 1 -
     * far_margin of it. between the two it falls linearly */
    float range, far_margin, near_ratio;
    int play_limit; /* how many times the effect may start, or -1 for any */
    /* 1 deletes a finished effect. 0 marks it finished, and play_effect returns
     * it for its caller to delete */
    int auto_delete;
} PlaybackInfo;

typedef struct {
    Vec3 position;
    Vec3 velocity;
    float speed;
    Vec3 delta; /* position less the listener's, in world units */
    /* distance is delta's length, and horizontal its length in XZ */
    float distance, horizontal;
    /* angle is delta's yaw, from 0 to ANGLE_FULL_TURN - 1. separation is the
     * absolute difference of angle and the listener's angle. it isn't wrapped,
     * so it can approach a full turn. pan_sign is -1 where angle is the greater
     * and 1 where it is the less. it is 0 where they match */
    int angle, separation, pan_sign;
} EffectPosition;

/* sdShotGetStat's SDS_SHOT_STAT and sdMidiGetStat's SDS_MIDI_STAT, which share
 * this layout */
typedef struct {
    short reserved;
    signed char volume, pan, fx_level, direct_level;
    short pitch, speed;
    unsigned time, address, error, flags;
} PortStatus;

/* the level at which a port feeds the effect program */
int sdShotSetFxLev(SDSHOT port, signed char level);
int sdMidiSetFxLev(SDMIDI port, signed char level);

/* sdShotPlay plays sound number sound of the driver's shot bank numbered
 * bank */
int sdShotStop(SDSHOT port);
int sdShotPlay(SDSHOT port, signed char bank, signed char sound,
               signed char priority);
/* a fade of 0 sets the level at once. PORT_VOLUME_MAX is a shot or MIDI
 * port's loudest volume */
enum { PORT_VOLUME_MAX = 127 };
int sdShotSetVol(SDSHOT port, signed char volume, int fade);
int sdShotSetPan(SDSHOT port, signed char pan, int fade);
int sdShotSetPitch(SDSHOT port, short pitch, int fade);

/* sdMidiPlay plays sequence number sound of the driver's sequence bank numbered
 * bank */
int sdMidiStop(SDMIDI port);
int sdMidiContinue(SDMIDI port);
int sdMidiPlay(SDMIDI port, signed char bank, signed char sound,
               signed char priority);
/* a pan of 0 is center, and a fade of 0 sets the level at once */
int sdMidiSetVol(SDMIDI port, signed char volume, int fade);
int sdMidiSetPan(SDMIDI port, signed char pan, int fade);
int sdMidiSetPitch(SDMIDI port, short pitch, int fade);

/* each returns 1 once it sets the level, and 0 for a null port. set_stream_pan
 * sets one channel, 0 for the left and 1 for the right */
int set_stream_volume(StreamPort *port, int volume);
int set_stream_pan(StreamPort *port, int channel, int pan);

/* each fills *status, whose flags hold PORT_FLAG_ bits */
int sdShotGetStat(SDSHOT port, PortStatus *status);
int sdMidiGetStat(SDMIDI port, PortStatus *status);

/* an effect's state: the action select_effect_state picks for an update, which
 * update_effect runs. EFFECT_NEW is a new effect's until its first update */
enum {
    EFFECT_NEW,
    EFFECT_IDLE,
    EFFECT_SET_DISABLED,
    EFFECT_CHANGE_SOURCE,
    EFFECT_SET_PAUSE,
    EFFECT_ACQUIRE_PORT,
    EFFECT_START,
    EFFECT_MIX,
    EFFECT_STOP,
    EFFECT_FINISH
};

typedef struct SoundEffect {
    Task task;
    int state;
    Task *owner;
    int type, id, channel;
    /* bank is an EffectBank. port_bank is the driver bank the sound plays from,
     * or for a stream its AFS partition */
    int bank;
    unsigned age;
    int bypass_preset, ignore_disable, task_camera_only,
        ignore_source_and_disable;
    int protect_port, status, can_repeat, in_range;
    int finished;
    int playing, interrupted, disabled, suspended, port_bank;
    int sound;
    int volume, pan, pitch;
    int play_count;
    EffectPosition previous, current;
    AudioPort *shot, *midi;
    StreamPort *stream;
    PlaybackInfo *info;
    int reserved;
} SoundEffect;

/* how play_effect plays a sound. the direct modes play it at once from driver
 * bank 0, and make no task. EFFECT_DIRECT_MIDI plays on MIDI port 0, and
 * EFFECT_DIRECT_SHOT on shot port 0. the channel modes take the effect's table
 * by the channel argument */
enum EffectMode {
    EFFECT_POSITIONAL,
    EFFECT_DIRECT_MIDI,
    EFFECT_DIRECT_SHOT,
    EFFECT_IGNORE_DISABLE,
    EFFECT_FULL_VOLUME,
    EFFECT_CHANNEL,
    EFFECT_CHANNEL_IGNORE_DISABLE,
    EFFECT_CAMERA,
    EFFECT_CAMERA_CHANNEL,
    EFFECT_ALWAYS
};

/* play sound from bank, an EffectBank. BANK_SYSTEM plays at once on MIDI port
 * 0, and BANK_GARAGE_SKATER and BANK_GARAGE_CHALLENGE on shot port 2. any other
 * sound gets an effect task under parent, or under the scene for a null
 * parent. the task takes a free ID from TASK_SOUND_EFFECT_FIRST to
 * TASK_SOUND_EFFECT_LAST. play_effect returns the effect when its auto_delete
 * is 0. it returns null when that is 1, and when it makes no task. it ignores
 * position, and position_effect places the effect. sound must index the
 * bank's table. BANK_ENEMY_1 to BANK_ENEMY_4 have none, so they need a channel
 * mode and an EffectChannel */
SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel);

/* BANK_SYSTEM's menu sounds. PLAY_MENU_SOUND plays one at once on MIDI port 0,
 * stopping what the port played */
enum { MENU_SOUND_CURSOR = 0, MENU_SOUND_CONFIRM = 1, MENU_SOUND_CANCEL = 3 };
#define PLAY_MENU_SOUND(id)                                                    \
    play_effect(EFFECT_DIRECT_MIDI, 0, 0, BANK_SYSTEM, (id), -1)

/* poll_effect_status reports the effect's port as an EffectPortStatus.
 * effect_can_repeat is 1 while play_count is below play_limit or the limit is
 * -1. effect_in_range is 1 while distance is within range or range is -1 */
int poll_effect_status(SoundEffect *effect);
int effect_can_repeat(SoundEffect *effect);
int effect_in_range(SoundEffect *effect);

/* these read the effects task's listener source and flags, and their previous
 * values. check_effects_task only looks the task up */
void select_effect_state(SoundEffect *effect);
void check_effects_task(SoundEffect *effect);
void apply_effect_disabled(SoundEffect *effect);
void change_effect_source(SoundEffect *effect);
void pause_effect(SoundEffect *effect);

/* stop_effect gives up the effect's port, and the effect may start again.
 * finish_effect deletes the effect when its auto_delete is 1, and otherwise
 * marks it finished */
void acquire_effect_port(SoundEffect *effect);
void mix_effect(SoundEffect *effect);
void start_effect_playback(SoundEffect *effect);
void stop_effect(SoundEffect *effect);
void finish_effect(SoundEffect *effect);

/* record the update's action in a command, with a copy of the effect's state.
 * a sound for which effect_uses_queue is 0 gets none */
void queue_effect(SoundEffect *effect);

/* *ceiling is the loudest volume mix_effect gives a shot or MIDI effect. an
 * effect gets it within near_ratio of range, and at any distance for a range
 * of -1. while the effects task's listener source is LISTENER_NONE, an effect
 * gets it at any distance too. adjust_effect_volume lowers it by 50 for
 * BANK_STAGE_SHOT's sound 18 and BANK_STAGE_MIDI's sound 4. it then raises a
 * ceiling below -40 to -40, or sets -127 at the last preset. it does so only
 * while the listener source is LISTENER_PLAYER and the effect's bypass_preset
 * is 0. adjust_effect_pan centers BANK_SKATER's SKATER_SPRAY_LOOP */
void adjust_effect_volume(SoundEffect *effect, int *ceiling);
void adjust_effect_pan(SoundEffect *effect);

/* 0 for the sounds that playing the history back leaves out, and 1 for the
 * rest */
int effect_uses_queue(SoundEffect *effect);

/* release_effect_port stops the effect's port and frees it. assign_effect_port
 * gives the effect a port of its group. another effect that holds the port
 * keeps it if its protect_port is set, and the effect gets none. any other
 * holder is stopped and marked finished, and deleted if the new effect's
 * auto_delete is 1 */
void release_effect_port(SoundEffect *effect);
void assign_effect_port(SoundEffect *effect);

/* move the effect to position, and measure it from the listener. a null
 * position measures it where it is, and a null effect does nothing */
void position_effect(SoundEffect *effect, Vec3 *position);

/* destroy_effect queues the effect's finish and releases its port */
void init_effect(Task *task);
void update_effect(Task *task);
void draw_effect(Task *task);
void destroy_effect(Task *task);

/* lookup_effect sets port_bank and info by the logical bank.
 * lookup_channel_effect then sets info by the channel */
void lookup_effect(SoundEffect *effect);
void lookup_channel_effect(SoundEffect *effect);

/* set protect_port for BANK_SYSTEM's sounds 12, 13 and 15 and for both
 * SKATER_SPRAY_LOOP sounds */
void set_port_protection(SoundEffect *effect);

#endif
