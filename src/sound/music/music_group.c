#include "sound/stream.h"

/* a challenge's result entries resolve to the challenge's own group. only
 * the stage and trial results have result groups */
void resolve_music_group(SoundDriver *driver)
{
    switch (driver->music_id) {
    case MUSIC_STOP:
        driver->music_group = MUSIC_GROUP_OFF;
        break;
    case MUSIC_TITLE:
        driver->music_group = MUSIC_GROUP_TITLE;
        break;
    case MUSIC_GARAGE:
        driver->music_group = MUSIC_GROUP_GARAGE;
        break;
    case MUSIC_SHIBUYA_1A:
    case MUSIC_SHIBUYA_2A:
    case MUSIC_SHIBUYA_3A:
    case MUSIC_SHIBUYA_4A:
    case MUSIC_KOGANE_1A:
    case MUSIC_KOGANE_2A:
    case MUSIC_KOGANE_3A:
    case MUSIC_KOGANE_4A:
    case MUSIC_BENTEN_1A:
    case MUSIC_BENTEN_2A:
    case MUSIC_BENTEN_3A:
    case MUSIC_BENTEN_4A:
    case MUSIC_BENTEN_5A:
    case MUSIC_FINAL:
    case MUSIC_BANTAM_A:
    case MUSIC_GRIND_SQUARE_A:
        driver->music_group = MUSIC_GROUP_FIRST;
        break;
    case MUSIC_SHIBUYA_1B:
    case MUSIC_SHIBUYA_2B:
    case MUSIC_SHIBUYA_3B:
    case MUSIC_SHIBUYA_4B:
    case MUSIC_KOGANE_1B:
    case MUSIC_KOGANE_2B:
    case MUSIC_KOGANE_3B:
    case MUSIC_KOGANE_4B:
    case MUSIC_BENTEN_1B:
    case MUSIC_BENTEN_2B:
    case MUSIC_BENTEN_3B:
    case MUSIC_BENTEN_4B:
    case MUSIC_BENTEN_5B:
    case MUSIC_BANTAM_B:
    case MUSIC_GRIND_SQUARE_B:
        driver->music_group = MUSIC_GROUP_SECOND;
        break;
    case MUSIC_TRIAL_FIRST:
    case MUSIC_TRIAL_FIRST + 1:
    case MUSIC_TRIAL_FIRST + 2:
    case MUSIC_TRIAL_FIRST + 3:
    case MUSIC_TRIAL_FIRST + 4:
    case MUSIC_TRIAL_FIRST + 5:
    case MUSIC_TRIAL_FIRST + 6:
    case MUSIC_TRIAL_FIRST + 7:
    case MUSIC_TRIAL_FIRST + 8:
    case MUSIC_TRIAL_FIRST + 9:
    case MUSIC_TRIAL_FIRST + 10:
    case MUSIC_TRIAL_FIRST + 11:
    case MUSIC_TRIAL_FIRST + 12:
    case MUSIC_TRIAL_FIRST + 13:
    case MUSIC_TRIAL_FIRST + 14:
    case MUSIC_TRIAL_EXTRA_FIRST:
    case MUSIC_TRIAL_EXTRA_FIRST + 1:
    case MUSIC_TRIAL_EXTRA_FIRST + 2:
#if MUSIC_TRIAL_SLOTS > 18
    case MUSIC_TRIAL_EXTRA_FIRST + 3:
    case MUSIC_TRIAL_EXTRA_FIRST + 4:
    case MUSIC_TRIAL_EXTRA_FIRST + 5:
#endif
    case MUSIC_PRACTICE_TITLE:
    case MUSIC_PRACTICE_FIRST:
    case MUSIC_PRACTICE_FIRST + 1:
    case MUSIC_PRACTICE_FIRST + 2:
    case MUSIC_PRACTICE_FIRST + 3:
    case MUSIC_PRACTICE_FIRST + 4:
    case MUSIC_PRACTICE_FIRST + 5:
    case MUSIC_PRACTICE_FIRST + 6:
    case MUSIC_PRACTICE_FIRST + 7:
    case MUSIC_PRACTICE_FIRST + 8:
    case MUSIC_PRACTICE_FIRST + 9:
    case MUSIC_PRACTICE_FIRST + 10:
    case MUSIC_PRACTICE_FIRST + 11:
    case MUSIC_PRACTICE_FIRST + 12:
    case MUSIC_PRACTICE_FIRST + 13:
    case MUSIC_PRACTICE_FIRST + 14:
    case MUSIC_PRACTICE_FIRST + 15:
    case MUSIC_PRACTICE_FIRST + 16:
    case MUSIC_PRACTICE_FIRST + 17:
#if MUSIC_TRIAL_SLOTS > 18
    case MUSIC_PRACTICE_FIRST + 18:
    case MUSIC_PRACTICE_FIRST + 19:
    case MUSIC_PRACTICE_FIRST + 20:
#endif
        driver->music_group = MUSIC_GROUP_TRIAL;
        break;
    case MUSIC_CORN:
    case MUSIC_CORN + 1:
    case MUSIC_CORN + 2:
        driver->music_group = MUSIC_GROUP_CORN;
        break;
    case MUSIC_COMBO:
    case MUSIC_COMBO + 1:
    case MUSIC_COMBO + 2:
        driver->music_group = MUSIC_GROUP_COMBO;
        break;
    case MUSIC_GARAM:
    case MUSIC_GARAM + 1:
    case MUSIC_GARAM + 2:
        driver->music_group = MUSIC_GROUP_GARAM;
        break;
    case MUSIC_YOYO:
    case MUSIC_YOYO + 1:
    case MUSIC_YOYO + 2:
        driver->music_group = MUSIC_GROUP_YOYO;
        break;
    case MUSIC_SODA:
    case MUSIC_SODA + 1:
    case MUSIC_SODA + 2:
        driver->music_group = MUSIC_GROUP_SODA;
        break;
    case MUSIC_GUM:
    case MUSIC_GUM + 1:
    case MUSIC_GUM + 2:
        driver->music_group = MUSIC_GROUP_GUM;
        break;
    case MUSIC_CUBE:
    case MUSIC_CUBE + 1:
    case MUSIC_CUBE + 2:
        driver->music_group = MUSIC_GROUP_CUBE;
        break;
    case MUSIC_BIS:
    case MUSIC_BIS + 1:
    case MUSIC_BIS + 2:
        driver->music_group = MUSIC_GROUP_BIS;
        break;
    case MUSIC_SUGAR:
    case MUSIC_SUGAR + 1:
    case MUSIC_SUGAR + 2:
        driver->music_group = MUSIC_GROUP_SUGAR;
        break;
    case MUSIC_POTS:
    case MUSIC_POTS + 1:
    case MUSIC_POTS + 2:
        driver->music_group = MUSIC_GROUP_POTS;
        break;
    case MUSIC_COMBO_AND_CUBE:
    case MUSIC_COMBO_AND_CUBE + 1:
    case MUSIC_COMBO_AND_CUBE + 2:
        driver->music_group = MUSIC_GROUP_COMBO_AND_CUBE;
        break;
    case MUSIC_RESULT_INTRO:
    case MUSIC_RESULT_A:
    case MUSIC_RESULT_B:
    case MUSIC_STAGE_RESULT:
        driver->music_group = MUSIC_GROUP_RESULT;
        break;
    case MUSIC_RESULT_FIRST:
    case MUSIC_RESULT_FIRST + 1:
    case MUSIC_RESULT_FIRST + 2:
    case MUSIC_RESULT_FIRST + 3:
    case MUSIC_RESULT_FIRST + 4:
    case MUSIC_RESULT_FIRST + 5:
    case MUSIC_RESULT_FIRST + 6:
    case MUSIC_RESULT_FIRST + 7:
    case MUSIC_RESULT_FIRST + 8:
    case MUSIC_RESULT_FIRST + 9:
    case MUSIC_RESULT_FIRST + 10:
    case MUSIC_RESULT_FIRST + 11:
    case MUSIC_RESULT_FIRST + 12:
    case MUSIC_RESULT_FIRST + 13:
    case MUSIC_RESULT_FIRST + 14:
    case MUSIC_RESULT_EXTRA_FIRST:
    case MUSIC_RESULT_EXTRA_FIRST + 1:
    case MUSIC_RESULT_EXTRA_FIRST + 2:
#if MUSIC_TRIAL_SLOTS > 18
    case MUSIC_RESULT_EXTRA_FIRST + 3:
    case MUSIC_RESULT_EXTRA_FIRST + 4:
    case MUSIC_RESULT_EXTRA_FIRST + 5:
#endif
        driver->music_group = MUSIC_GROUP_TRIAL_RESULT;
        break;
    case MUSIC_RESULT_CORN:
    case MUSIC_RESULT_CORN + 1:
    case MUSIC_RESULT_CORN + 2:
        driver->music_group = MUSIC_GROUP_CORN;
        break;
    case MUSIC_RESULT_COMBO:
    case MUSIC_RESULT_COMBO + 1:
    case MUSIC_RESULT_COMBO + 2:
        driver->music_group = MUSIC_GROUP_COMBO;
        break;
    case MUSIC_RESULT_GARAM:
    case MUSIC_RESULT_GARAM + 1:
    case MUSIC_RESULT_GARAM + 2:
        driver->music_group = MUSIC_GROUP_GARAM;
        break;
    case MUSIC_RESULT_YOYO:
    case MUSIC_RESULT_YOYO + 1:
    case MUSIC_RESULT_YOYO + 2:
        driver->music_group = MUSIC_GROUP_YOYO;
        break;
    case MUSIC_RESULT_SODA:
    case MUSIC_RESULT_SODA + 1:
    case MUSIC_RESULT_SODA + 2:
        driver->music_group = MUSIC_GROUP_SODA;
        break;
    case MUSIC_RESULT_GUM:
    case MUSIC_RESULT_GUM + 1:
    case MUSIC_RESULT_GUM + 2:
        driver->music_group = MUSIC_GROUP_GUM;
        break;
    case MUSIC_RESULT_CUBE:
    case MUSIC_RESULT_CUBE + 1:
    case MUSIC_RESULT_CUBE + 2:
        driver->music_group = MUSIC_GROUP_CUBE;
        break;
    case MUSIC_RESULT_BIS:
    case MUSIC_RESULT_BIS + 1:
    case MUSIC_RESULT_BIS + 2:
        driver->music_group = MUSIC_GROUP_BIS;
        break;
    case MUSIC_RESULT_SUGAR:
    case MUSIC_RESULT_SUGAR + 1:
    case MUSIC_RESULT_SUGAR + 2:
        driver->music_group = MUSIC_GROUP_SUGAR;
        break;
    case MUSIC_RESULT_POTS:
    case MUSIC_RESULT_POTS + 1:
    case MUSIC_RESULT_POTS + 2:
        driver->music_group = MUSIC_GROUP_POTS;
        break;
    case MUSIC_RESULT_COMBO_AND_CUBE:
    case MUSIC_RESULT_COMBO_AND_CUBE + 1:
    case MUSIC_RESULT_COMBO_AND_CUBE + 2:
        driver->music_group = MUSIC_GROUP_COMBO_AND_CUBE;
        break;
    case MUSIC_JUKEBOX_FALLBACK:
        driver->music_group = MUSIC_GROUP_GARAGE;
        break;
    case MUSIC_JUKEBOX_FIRST:
    case MUSIC_JUKEBOX_FIRST + 1:
    case MUSIC_JUKEBOX_FIRST + 2:
    case MUSIC_JUKEBOX_FIRST + 3:
    case MUSIC_JUKEBOX_FIRST + 4:
    case MUSIC_JUKEBOX_FIRST + 5:
    case MUSIC_JUKEBOX_FIRST + 6:
    case MUSIC_JUKEBOX_FIRST + 7:
    case MUSIC_JUKEBOX_FIRST + 8:
    case MUSIC_JUKEBOX_FIRST + 9:
    case MUSIC_JUKEBOX_FIRST + 10:
    case MUSIC_JUKEBOX_FIRST + 11:
    case MUSIC_JUKEBOX_FIRST + 12:
    case MUSIC_JUKEBOX_FIRST + 13:
    case MUSIC_JUKEBOX_FIRST + 14:
    case MUSIC_JUKEBOX_FIRST + 15:
    case MUSIC_JUKEBOX_FIRST + 16:
    case MUSIC_JUKEBOX_FIRST + 17:
    case MUSIC_JUKEBOX_FIRST + 18:
    case MUSIC_JUKEBOX_FIRST + 19:
    case MUSIC_JUKEBOX_FIRST + 20:
    case MUSIC_JUKEBOX_FIRST + 21:
    case MUSIC_JUKEBOX_FIRST + 22:
    case MUSIC_JUKEBOX_FIRST + 23:
    case MUSIC_JUKEBOX_FIRST + 24:
    case MUSIC_JUKEBOX_LAST:
        driver->music_group = MUSIC_GROUP_JUKEBOX;
        break;
    case MUSIC_RETRY:
        driver->music_group = MUSIC_GROUP_RETRY;
        break;
    case MUSIC_DEMO_INTRO:
    case MUSIC_DEMO:
    case MUSIC_DEMO_32:
        driver->music_group = MUSIC_GROUP_DEMO;
        break;
    case MUSIC_ENDING:
        driver->music_group = MUSIC_GROUP_ENDING;
        break;
    }
}
