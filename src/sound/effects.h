#ifndef JGR_EFFECTS_H
#define JGR_EFFECTS_H

#include "sound/sound.h"
#include "sound/adx.h"
#include "sound/driver.h"
#include "sound/listener.h"

enum { EFFECTS_TASK = 562, SOUND_PORT_COUNT = 8, STREAM_PORT_COUNT = 3 };
/* the IDs play_effect gives its effect tasks */
enum { TASK_SOUND_EFFECT_FIRST = 563, TASK_SOUND_EFFECT_LAST = 662 };
/* the driver's shot banks and MIDI banks, which set_effect_slot records */
enum { SHOT_BANK_COUNT = 7, MIDI_BANK_COUNT = 3 };

typedef struct {
    Task task;
    int reserved;
    int source, previous_source, change;
    int previous_disabled, disabled;
    int setting, previous_setting;
    Listener listener, previous;
    int paused, previous_paused;
    int level, reserved_level;
    /* the sound_loads entry loaded into each shot and MIDI bank, or -1. the
     * game never reads them */
    int shot_banks[SHOT_BANK_COUNT];
    int reserved_shot;
    int midi_banks[MIDI_BANK_COUNT];
    int reserved_banks[14];
} EffectsTask;

typedef struct {
    SDHANDLE *handle;
    struct SoundEffect *owner;
} AudioPort;

typedef struct {
    ADXT handle;
    int reserved;
    struct SoundEffect *owner;
} StreamPort;

/* owner is the effect that holds the port, or null. the sounds play_effect
 * plays at once stop whatever their port plays, and leave its owner as it
 * was */
extern AudioPort shot_ports[SOUND_PORT_COUNT], midi_ports[SOUND_PORT_COUNT];

/* streams' indexes: one stream plays the music, one the voices and one the
 * stream effects */
enum { STREAM_MUSIC, STREAM_VOICE, STREAM_EFFECTS };
extern StreamPort streams[];

enum ListenerSource { LISTENER_NONE, LISTENER_PLAYER, LISTENER_CAMERA };
enum ListenerChange {
    LISTENER_UNCHANGED,
    LISTENER_TO_CAMERA,
    LISTENER_TO_PLAYER
};
enum { SLOT_SHOT, SLOT_MIDI };

/* both leave MIDI port 0, which plays the menu sounds, as it is.
 * set_effect_level sets the effect input level of every other shot and MIDI
 * port. without the effects task it does nothing. reset_effect_ports stops the
 * same ports and streams[STREAM_EFFECTS], and sets the ports to PORT_VOLUME_MAX
 * and center pan */
void set_effect_level(int level);
void reset_effect_ports(void);

/* update_effects_task runs these in order. update_effects picks the task's
 * listener source and copies the listener from current_camera. the next three
 * copy queue_disabled, effect_setting and queue_paused, and keep the values
 * they replace */
void update_effects(EffectsTask *task);
void update_effects_disabled(EffectsTask *task);
void update_effect_level(EffectsTask *task);
void update_effects_paused(EffectsTask *task);
void finish_effects_update(EffectsTask *task);

/* update_effect_level turns it into the effect input level, from 0 for setting
 * 0 to 100 for setting 5. it must be 0 to 5 */
extern int effect_setting;

/* reset_effects runs reset_effect_ports, then stops the music and the voice
 * stream */
void reset_effects(void);

/* the effects task must exist while any effect updates or any effect's command
 * runs. both find it by EFFECTS_TASK and use it unchecked */
void init_effects_task(EffectsTask *task);
void update_effects_task(EffectsTask *task);
void draw_effects_task(EffectsTask *task);
void destroy_effects_task(EffectsTask *task);

/* record value, a sound_loads entry, as loaded into a driver bank. kind is
 * SLOT_SHOT for shot bank index, or SLOT_MIDI for MIDI bank index. index must
 * be below SHOT_BANK_COUNT or MIDI_BANK_COUNT, which only the GCC port
 * checks */
void set_effect_slot(int kind, int index, int value);

#endif
