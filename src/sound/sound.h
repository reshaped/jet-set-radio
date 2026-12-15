#ifndef JGR_SOUND_H
#define JGR_SOUND_H

#include "task/task.h"

/* SOUND_STEREO and SOUND_MONO are the console's sound settings, SYD_CFG_STEREO
 * and SYD_CFG_MONO. SOUND_CONSOLE tells set_sound_mode to read the console's.
 * sdSndSetPanMode's PAN_MONO and PAN_STEREO run the other way */
enum { SOUND_TASK = 663, SOUND_CONSOLE = -1, SOUND_STEREO = 0, SOUND_MONO = 1 };
enum { PAN_MONO, PAN_STEREO };
/* the sound task's states. nothing sets SOUND_TIMING */
enum { SOUND_IDLE, SOUND_TIMING };

typedef struct {
    Task task;
    int state;
    Task *driver;
    int music_id, music_group;
    int music_stage, music_area, music_set;
    int previous_music_id, previous_music_group;
    int previous_stage, previous_area, previous_set;
    int music_changed, group_changed;
    int age, timer; /* age counts updates, and timer those in SOUND_TIMING */
    int pan_mode, volume;
    int disabled;
    int preset;
    int reserved[42];
} SoundTask;

/* config_result is the last result of init_resources' GD-ROM directory calls or
 * of syCfgGetSoundMode. sound_result is the sound library's last */
extern int config_result, sound_result;

/* the current preset's volumes, as set_sound_preset sets them. mix_effect
 * bounds a shot or MIDI effect's volume by effect_volume_max and
 * effect_volume_min. it bounds a stream effect's by stream_effect_max and
 * stream_effect_min. it reads them only while the effects task's listener
 * source is LISTENER_PLAYER and the effect's bypass_preset is 0.
 * mix_effect_command reads effect_volume_max and effect_volume_min under any
 * listener source, and play_effect plays BANK_SYSTEM's sounds at
 * effect_volume_max. music_volume is the music's, and localized_track_volume
 * and fixed_track_volume are the voices' */
extern int current_preset, effect_volume_max, effect_volume_min;
extern int stream_effect_max, stream_effect_min;
extern int music_volume, localized_track_volume, fixed_track_volume;

/* create the sound task and, as its child, the sound driver. arg carries the
 * driver's first MusicId, or MUSIC_STOP for none */
Task *create_sound(Task *parent, void *arg);
/* set the driver's pan mode and master volume for SOUND_STEREO or SOUND_MONO.
 * it saves the mode to the console and game_settings. SOUND_CONSOLE takes the
 * console's setting. without the sound task set_sound_mode does nothing */
void set_sound_mode(int mode);
/* 1 lowers the master volume for the console's setting and sets the sound
 * task's disabled. 0 restores the volume and clears disabled. the task's next
 * update sets disabled from queue_disabled again */
void lower_master_volume(int lower);
/* the sound balances set_sound_preset takes, and the middle one, which the
 * sound task starts at */
enum { SOUND_PRESETS = 17, SOUND_PRESET_CENTER = 8 };
/* preset is the sound balance, from 0 to SOUND_PRESETS - 1. only the port
 * checks it. without the sound task set_sound_preset does nothing */
void set_sound_preset(int preset);

/* copy queue_disabled into sound->disabled. once select_music has set
 * music_changed or group_changed it returns the task to SOUND_IDLE, and nothing
 * clears either */
void update_sound_state(SoundTask *sound);

/* the same as reset_effects */
void reset_music_effects(void);

#endif
