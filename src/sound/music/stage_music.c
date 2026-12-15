#include "sound/music.h"
#include "sound/stream.h"
#include "task/stage.h"
#include "task/demo.h"

void start_stage_music(void)
{
    find_task(SOUND_TASK);
    if (get_play_state() != PLAY_TRICK_TRIAL) {
        choose_stage_music();
    }
}

void stage_music_hook(void)
{
}

void select_previous_demo_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    int demo = queued_demo();
    if (sound->music_group != MUSIC_GROUP_DEMO) {
        /* demos 0 and 31 are DEMO_01 and DEMO_32 in task/demo.c's
         * catalogue */
        switch (demo) {
        case 0:
            select_music(MUSIC_DEMO_INTRO);
            break;
        case 31:
            select_music(MUSIC_DEMO_32);
            break;
        }
    }
}

void select_results_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    int music;
    stage_primary_id();
    reset_effect_ports();
    select_localized_stream_track(-1);
    driver->area_mix = MIX_UNSET;
    switch (sound->music_set) {
    case SET_STAGE:
        switch (sound->music_group) {
        case MUSIC_GROUP_FIRST:
        case MUSIC_GROUP_SECOND:
            switch (sound->music_id) {
            case MUSIC_SHIBUYA_1A:
            case MUSIC_SHIBUYA_1B:
            case MUSIC_SHIBUYA_3A:
            case MUSIC_SHIBUYA_3B:
            case MUSIC_KOGANE_1A:
            case MUSIC_KOGANE_1B:
            case MUSIC_KOGANE_3A:
            case MUSIC_KOGANE_3B:
            case MUSIC_BENTEN_2A:
            case MUSIC_BENTEN_2B:
            case MUSIC_BENTEN_4A:
            case MUSIC_BENTEN_4B:
                music = MUSIC_RESULT_B;
                break;
            case MUSIC_BANTAM_A:
            case MUSIC_BANTAM_B:
            case MUSIC_GRIND_SQUARE_A:
            case MUSIC_GRIND_SQUARE_B:
                music = MUSIC_STAGE_RESULT;
                break;
            case MUSIC_FINAL:
                return;
            default:
                music = MUSIC_RESULT_A;
                break;
            }
            break;
        case MUSIC_GROUP_TRIAL:
            switch (sound->music_id) {
            case MUSIC_TRIAL_FIRST:
            case MUSIC_PRACTICE_FIRST:
                music = MUSIC_RESULT_FIRST;
                break;
            case MUSIC_TRIAL_FIRST + 1:
            case MUSIC_PRACTICE_FIRST + 1:
                music = MUSIC_RESULT_FIRST + 1;
                break;
            case MUSIC_TRIAL_FIRST + 2:
            case MUSIC_PRACTICE_FIRST + 2:
                music = MUSIC_RESULT_FIRST + 2;
                break;
            case MUSIC_TRIAL_FIRST + 3:
            case MUSIC_PRACTICE_FIRST + 3:
                music = MUSIC_RESULT_FIRST + 3;
                break;
            case MUSIC_TRIAL_FIRST + 4:
            case MUSIC_PRACTICE_FIRST + 4:
                music = MUSIC_RESULT_FIRST + 4;
                break;
            case MUSIC_TRIAL_FIRST + 5:
            case MUSIC_PRACTICE_FIRST + 5:
                music = MUSIC_RESULT_FIRST + 5;
                break;
            case MUSIC_TRIAL_FIRST + 6:
            case MUSIC_PRACTICE_FIRST + 6:
                music = MUSIC_RESULT_FIRST + 6;
                break;
            case MUSIC_TRIAL_FIRST + 7:
            case MUSIC_PRACTICE_FIRST + 7:
                music = MUSIC_RESULT_FIRST + 7;
                break;
            case MUSIC_TRIAL_FIRST + 8:
            case MUSIC_PRACTICE_FIRST + 8:
                music = MUSIC_RESULT_FIRST + 8;
                break;
            case MUSIC_TRIAL_FIRST + 9:
            case MUSIC_PRACTICE_FIRST + 9:
                music = MUSIC_RESULT_FIRST + 9;
                break;
            case MUSIC_TRIAL_FIRST + 10:
            case MUSIC_PRACTICE_FIRST + 10:
                music = MUSIC_RESULT_FIRST + 10;
                break;
            case MUSIC_TRIAL_FIRST + 11:
            case MUSIC_PRACTICE_FIRST + 11:
                music = MUSIC_RESULT_FIRST + 11;
                break;
            case MUSIC_TRIAL_FIRST + 12:
            case MUSIC_PRACTICE_FIRST + 12:
                music = MUSIC_RESULT_FIRST + 12;
                break;
            case MUSIC_TRIAL_FIRST + 13:
            case MUSIC_PRACTICE_FIRST + 13:
                music = MUSIC_RESULT_FIRST + 13;
                break;
            case MUSIC_TRIAL_FIRST + 14:
            case MUSIC_PRACTICE_FIRST + 14:
                music = MUSIC_RESULT_FIRST + 14;
                break;
            case MUSIC_TRIAL_EXTRA_FIRST:
            case MUSIC_PRACTICE_FIRST + 15:
                music = MUSIC_RESULT_EXTRA_FIRST;
                break;
            case MUSIC_TRIAL_EXTRA_FIRST + 1:
            case MUSIC_PRACTICE_FIRST + 16:
                music = MUSIC_RESULT_EXTRA_FIRST + 1;
                break;
            case MUSIC_TRIAL_EXTRA_FIRST + 2:
            case MUSIC_PRACTICE_FIRST + 17:
                music = MUSIC_RESULT_EXTRA_FIRST + 2;
                break;
#if MUSIC_TRIAL_SLOTS > 18
            case MUSIC_TRIAL_EXTRA_FIRST + 3:
            case MUSIC_PRACTICE_FIRST + 18:
                music = MUSIC_RESULT_EXTRA_FIRST + 3;
                break;
            case MUSIC_TRIAL_EXTRA_FIRST + 4:
            case MUSIC_PRACTICE_FIRST + 19:
                music = MUSIC_RESULT_EXTRA_FIRST + 4;
                break;
            case MUSIC_TRIAL_EXTRA_FIRST + 5:
            case MUSIC_PRACTICE_FIRST + 20:
                music = MUSIC_RESULT_EXTRA_FIRST + 5;
                break;
#endif
            default:
                return;
            }
            break;
        default:
            return;
        }
        break;
    case SET_CORN_1:
        music = MUSIC_RESULT_CORN;
        break;
    case SET_CORN_2:
        music = MUSIC_RESULT_CORN + 1;
        break;
    case SET_CORN_3:
        music = MUSIC_RESULT_CORN + 2;
        break;
    case SET_COMBO_1:
        music = MUSIC_RESULT_COMBO;
        break;
    case SET_COMBO_2:
        music = MUSIC_RESULT_COMBO + 1;
        break;
    case SET_COMBO_3:
        music = MUSIC_RESULT_COMBO + 2;
        break;
    case SET_GARAM_1:
        music = MUSIC_RESULT_GARAM;
        break;
    case SET_GARAM_2:
        music = MUSIC_RESULT_GARAM + 1;
        break;
    case SET_GARAM_3:
        music = MUSIC_RESULT_GARAM + 2;
        break;
    case SET_YOYO:
        /* SET_YOYO and SET_SODA have no _1, _2 and _3 sets. each takes the
         * third of its three result entries, as SET_CORN_3 does */
        music = MUSIC_RESULT_YOYO + 2;
        break;
    case SET_SODA:
        music = MUSIC_RESULT_SODA + 2;
        break;
    case SET_GUM_1:
        music = MUSIC_RESULT_GUM;
        break;
    case SET_GUM_2:
        music = MUSIC_RESULT_GUM + 1;
        break;
    case SET_GUM_3:
        music = MUSIC_RESULT_GUM + 2;
        break;
    case SET_CUBE_1:
        music = MUSIC_RESULT_CUBE;
        break;
    case SET_CUBE_2:
        music = MUSIC_RESULT_CUBE + 1;
        break;
    case SET_CUBE_3:
        music = MUSIC_RESULT_CUBE + 2;
        break;
    case SET_BIS_1:
        music = MUSIC_RESULT_BIS;
        break;
    case SET_BIS_2:
        music = MUSIC_RESULT_BIS + 1;
        break;
    case SET_BIS_3:
        music = MUSIC_RESULT_BIS + 2;
        break;
    case SET_SUGAR_1:
        music = MUSIC_RESULT_SUGAR;
        break;
    case SET_SUGAR_2:
        music = MUSIC_RESULT_SUGAR + 1;
        break;
    case SET_SUGAR_3:
        music = MUSIC_RESULT_SUGAR + 2;
        break;
    case SET_POTS_1:
        music = MUSIC_RESULT_POTS;
        break;
    case SET_POTS_2:
        music = MUSIC_RESULT_POTS + 1;
        break;
    case SET_POTS_3:
        music = MUSIC_RESULT_POTS + 2;
        break;
    case SET_COMBO_AND_CUBE_1:
        music = MUSIC_RESULT_COMBO_AND_CUBE;
        break;
    case SET_COMBO_AND_CUBE_2:
        music = MUSIC_RESULT_COMBO_AND_CUBE + 1;
        break;
    case SET_COMBO_AND_CUBE_3:
        music = MUSIC_RESULT_COMBO_AND_CUBE + 2;
        break;
    default:
        return;
    }
    if (sound->music_id != music) {
        select_music(music);
    }
}

void select_retry_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    reset_effect_ports();
    select_localized_stream_track(-1);
    if (sound->music_id != MUSIC_RETRY) {
        select_music(MUSIC_RETRY);
    }
    switch (driver->area_mix) {
    case MIX_FIRST:
        driver->area_mix = MIX_RETRY_SECOND;
        break;
    case MIX_SECOND:
        driver->area_mix = MIX_RETRY_FIRST;
        break;
    case MIX_RETRY_SECOND:
        driver->area_mix = MIX_UNSET;
        break;
    case MIX_RETRY_FIRST:
        driver->area_mix = MIX_UNSET;
        break;
    }
}
