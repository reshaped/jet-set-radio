#ifndef JGR_AMBIENT_SOUND_H
#define JGR_AMBIENT_SOUND_H

#include "sound/playback.h"

/* update_ambient_sound's owner is a StageGroupTask, whose first
 * AMBIENT_SOURCE_COUNT effects are the ambient sources'. it does nothing while
 * queue_busy is set. without the HUD it deletes those effects, and sets
 * ambient_timer back to 0 if there were any. otherwise it counts the tick in
 * ambient_timer and walks the sources every 3 seconds. it deletes the effect
 * of a source out of the camera's reach. it deletes a finished effect too.
 * it positions every other effect. a source within reach that has no effect
 * gets one, unless attract_playback is set */
extern int ambient_timer;
void init_ambient_timer(void);
void reset_ambient_timer(void);
void update_ambient_sound(Task *owner);
void fade_out_demo(void);

/* object_sound gives a stage object's sound, or -1 for none, and
 * object_sound_bank the bank that sound plays from. play_object_sound plays
 * sounds 7, 8 and 12 from BANK_STAGE_MIDI. it plays 27 to 34 and 42 to 44 from
 * BANK_STAGE_SHOT, and returns null for any other sound */
int object_sound(int id);
int object_sound_bank(int id);
SoundEffect *play_object_sound(Task *parent, int sound, Vec3 *position);
void position_object_sound(SoundEffect *effect, Vec3 *position);

#endif
