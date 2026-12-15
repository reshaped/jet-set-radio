#ifndef JGR_PLAYER_SOUND_H
#define JGR_PLAYER_SOUND_H

#include "player/player.h"
#include "sound/playback.h"

/* a sound task, a child of the skater's. effect is the sound play_effect
 * started for it, or null */
typedef struct {
    Task task;
    SoundEffect *effect;
} PlayerSound;

/* play_indexed_player_effect's cues, and play_player_surface's sounds by
 * Player.primary_tag. a negative surface sound plays nothing */
extern int player_effect_sounds[8], player_surface_sounds[64];

/* the PlayerSound callbacks. arg holds the bank in its high 16 bits and the
 * sound in its low 16. init_stage_shot's arg is the sound alone, of
 * BANK_STAGE_SHOT. each update keeps its sound at the skater. the voice and
 * the loops follow Player.voice_position, and the others effect_position. a
 * task ends once its sound finishes, but a loop's task waits for the skater
 * to delete it. a task without a sound ends on its first update */
void init_player_sound(PlayerSound *, void *);
void init_player_voice(PlayerSound *, void *);
void init_grind_loop(PlayerSound *, void *);
void init_spray_loop(PlayerSound *, void *);
void init_stage_shot(PlayerSound *, void *);

void update_player_sound(PlayerSound *);
void update_player_voice(PlayerSound *);
void update_grind_loop(PlayerSound *);
void update_spray_loop(PlayerSound *);
void update_stage_shot(PlayerSound *);

/* every function from here to the end of this header plays nothing during
 * attract playback. a cue plays at once on BANK_SYSTEM, in no task of its
 * own. a sound or a voice plays in a PlayerSound task. none starts while
 * every sound task ID is taken. where Player.effect_bank is BANK_RIVAL, no
 * sound numbered above 8 plays */

/* start_grind_loop starts the grind loop: sound 1 of Player.effect_bank
 * where Player.primary_tag is in hit_tags_3_15, and sound 2 elsewhere.
 * start_spray_loop starts the spray loop, sound 0. each returns the task, or
 * null when no sound starts. update_player_motion deletes the task when the
 * grind or the spray ends */
PlayerSound *start_grind_loop(Player *player);
PlayerSound *start_spray_loop(Player *player);

/* play a voice of Player.voice_bank. play_damage_voice plays voice 3 or 4 at
 * random, and the others the voices their names give */
void play_damage_voice(Player *player);
void play_player_voice_0_or_1(Player *player);
void play_player_voice_7_to_9(Player *player);
void player_voice_0(Player *player);
void player_voice_10(Player *player);
void player_voice_12(Player *player);
void player_voice_15(Player *player);

/* player_effect_N plays cue N. player_sound_N and player_hit_sound_N play
 * sound N of Player.effect_bank, but player_sound_40 plays BANK_STAGE_SHOT's
 * sound 40. play_player_spray_pickup and play_player_health_pickup play
 * sound 11 of Player.effect_bank */
void player_effect_11(Player *player);
void player_effect_13(Player *player);
void play_player_spray_pickup(Player *player);
void play_player_health_pickup(Player *player);
void player_effect_15(Player *player);

/* play_player_contact plays sound 8 where Player.primary_tag is in
 * contact_effect_8_tags, and sound 6 elsewhere. play_player_hit_N plays sound
 * N, or sound 5 where Player.secondary_tag is in hit_tag_18 */
void play_player_contact(Player *player);
void player_sound_9(Player *player);
void player_sound_18(Player *player);
void player_sound_7(Player *player);
void play_player_hit_3(Player *player);
void play_player_hit_4(Player *player);
void player_effect_10(Player *player);
void player_effect_12(Player *player);

/* play_indexed_player_effect plays the cue player_effect_sounds[index].
 * play_player_surface plays a footfall's sound: 17 while Player.boost_timer
 * runs, 15 in water, and otherwise player_surface_sounds' entry for
 * Player.primary_tag. an index or a tag outside its table plays nothing in
 * the port. the original reads outside the table */
void play_indexed_player_effect(Player *player, int index);
void player_hit_sound_3(Player *player);
void play_player_surface(Player *player);
void player_sound_12(Player *player);
void player_hit_sound_4(Player *player);
void player_sound_40(Player *player);

/* play_player_stagger_voice and play_player_bump_voice play voice 5 or 6 at
 * random. player_timed_voice counts Player.voice_timer up. when it reaches a
 * second of ticks, it plays voice 0, voice 1 or nothing, at random */
void play_player_stagger_voice(Player *player);
void play_player_bump_voice(Player *player);
void player_timed_voice(Player *player);

#endif
