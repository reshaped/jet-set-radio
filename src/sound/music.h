#ifndef JGR_MUSIC_H
#define JGR_MUSIC_H

enum { JUKEBOX_TRACKS = 26 };
/* these select a scene's playlist through select_music, which needs the sound
 * task and the sound driver. select_card_music changes only MUSIC_TITLE to
 * MUSIC_GARAGE */
void select_practice_title_music(void);
void select_demo_music(void);
void select_previous_demo_music(void);
void select_garage_music(void);
void select_graffiti_music(void);
void select_card_music(void);

/* index 0 to JUKEBOX_TRACKS - 1 selects that jukebox track, and any other index
 * MUSIC_GARAGE. without the sound task it does nothing */
void select_jukebox_music(int index);

/* choose_stage_music picks a stage's playlist by its district, area and music
 * set, and by the mix driver->area_mix holds. start_stage_music runs it
 * except in a trick trial */
void start_stage_music(void);
void choose_stage_music(void);
void stage_music_hook(void);
void select_results_music(void);
void select_retry_music(void);

/* each but transition_music_hook, which does nothing, needs the sound task and
 * the sound driver. select_ending_music and reset_pause_quit_sound stop the
 * effects and the voice stream first */
void select_ending_music(void);
void select_save_music(void);
void reset_pause_quit_sound(void);
void transition_music_hook(void);
void stop_options_music(void);
void stop_graffiti_music(void);
void stop_music(void);

/* a mission's music set, as stage_primary_id gives it. choose_stage_music plays
 * SET_STAGE by district and area. it plays each other set by its own MusicId
 * entries, which follow another order */
enum ChallengeMusic {
    SET_STAGE = 0,
    SET_COMBO_1,
    SET_COMBO_2,
    SET_COMBO_3,
    SET_SUGAR_1,
    SET_GARAM_1,
    SET_GARAM_2,
    SET_GARAM_3,
    SET_BIS_1,
    SET_BIS_2,
    SET_BIS_3,
    SET_SODA,
    SET_CUBE_1,
    SET_CUBE_2,
    SET_CUBE_3,
    SET_YOYO,
    SET_GUM_1,
    SET_GUM_2,
    SET_GUM_3,
    SET_CORN_1,
    SET_CORN_2,
    SET_CORN_3,
    SET_POTS_1,
    SET_POTS_2,
    SET_POTS_3,
    SET_SUGAR_2,
    SET_SUGAR_3,
    SET_COMBO_AND_CUBE_1,
    SET_COMBO_AND_CUBE_2,
    SET_COMBO_AND_CUBE_3
};

#endif
