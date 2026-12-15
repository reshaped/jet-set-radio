#ifndef JGR_ENEMY_SOUND_H
#define JGR_ENEMY_SOUND_H

#include "task/task.h"
#include "motion/vec3.h"

/* each type's selector maps a cue, with a variant, to a code of its own */
enum EnemySoundCue {
    ENEMY_CUE_WAKE,
    ENEMY_CUE_GROUP_ATTACK,
    ENEMY_CUE_AIM,
    ENEMY_CUE_DISPATCH,
    ENEMY_CUE_ATTACK,
    ENEMY_CUE_MOVE,
    ENEMY_CUE_ONISHIMA,
    ENEMY_CUE_AIRBORNE
};

/* codes for play_enemy_sound. ENEMY_SFX_MOVE_SOLO to ENEMY_SFX_MOVE_LARGE are
 * the movement loops by group size, samples 3 to 5 of BANK_ENEMY_MIDI.
 * ENEMY_SFX_ONISHIMA is sample 7 of group 17, ENEMY_ONISHIMA's bank */
enum EnemySoundCode {
    ENEMY_SFX_MOVE_SOLO = -65533,
    ENEMY_SFX_MOVE_SMALL = -65532,
    ENEMY_SFX_MOVE_LARGE = -65531,
    ENEMY_SFX_ONISHIMA = 0x110007
};

/* a type's selector, which returns a code for cue and variant, or -1 for
 * none */
typedef int (*EnemySoundSelector)(int cue, int variant);

/* the groups past the enemy banks. update_enemy_controller loads their sounds
 * into BANK_ENEMY_1 and BANK_ENEMY_2, the sound banks of resident slots 0 and
 * 1 */
enum { ENEMY_SOUND_ROKKAKU = 23, ENEMY_SOUND_FINAL = 24 };

enum { ENEMY_SOUND_CHANNELS = 25 };
#define ENEMY_SOUND_SELECTORS 31

/* indexed by a code's group. an entry names the set of sounds loaded into the
 * group's sound bank. play_effect takes it as the channel of the group's
 * codes. a negative entry loads none */
extern int enemy_sound_channels[ENEMY_SOUND_CHANNELS];
/* indexed by EnemyType, with a null entry for a type without sounds */
extern EnemySoundSelector enemy_sound_selectors[ENEMY_SOUND_SELECTORS];

/* play the code that type's selector gives for cue and variant. for a type
 * without a selector, or a code of -1, play nothing and return null. type must
 * be below ENEMY_SOUND_SELECTORS, which the original doesn't check */
struct SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *position, int type,
                                         int cue, int variant);
/* play the sample in code's low half. a negative code plays from
 * BANK_ENEMY_MIDI. any other code's high half is its group, below
 * ENEMY_SOUND_CHANNELS. the group's bank must be resident, and the code plays
 * from its slot's sound bank. during attract playback, play nothing and return
 * null */
struct SoundEffect *play_enemy_sound(Task *parent, Vec3 *position, int code);

/* the entries of enemy_sound_selectors */
int select_police_sound(int cue, int variant);
int select_riot_police_sound(int cue, int variant);
int select_pack_sound(int cue, int variant);
int select_killer_sound(int cue, int variant);
int select_riot_police_wide_sound(int cue, int variant);
int select_bomb_sound(int cue, int variant);
int select_guard_sound(int cue, int variant);
int select_parachutist_sound(int cue, int variant);
int select_rocket_sound(int cue, int variant);
int select_fire_squad_sound(int cue, int variant);
int select_beam_sound(int cue, int variant);
int select_onishima_sound(int cue, int variant);
int select_turban_sound(int cue, int variant);
int select_denki_sound(int cue, int variant);
int select_vehicle_sound(int cue, int variant);
int select_parachutist_vehicle_sound(int cue, int variant);
int select_killer_vehicle_sound(int cue, int variant);

#endif
