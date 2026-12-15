#include "sound/sound_test.h"
#include "sound/sound_test_strings.h"

SoundTestStrings sound_test_strings = {
#include "content/sound_test_strings.inc"
};

/* the original passes each label to sprintf as the format. the port copies it
 * with strcpy. that writes the same bytes while no label holds a % */
#ifdef __MWERKS__
#define COPY_NAME(field) sprintf(buffer, sound_test_strings.field)
#else
#include <string.h>
#define COPY_NAME(field) strcpy(buffer, sound_test_strings.field)
#endif

/* the switch labels IDs past the browse range too. enter_sound_test opens
 * the test on whatever music_id the sound task holds */
void sound_test_name(SoundTest *test, char *buffer)
{
    switch (test->music_id) {
    case MUSIC_STOP:
        COPY_NAME(stopped);
        break;
    case MUSIC_TITLE:
        COPY_NAME(title);
        break;
    case MUSIC_GARAGE:
        COPY_NAME(garage);
        break;
    case MUSIC_DEMO_INTRO:
        COPY_NAME(djdemo_1);
        break;
    case MUSIC_DEMO:
        COPY_NAME(djdemo_2);
        break;
    case MUSIC_ENDING:
        COPY_NAME(ending);
        break;
    case MUSIC_SHIBUYA_1A:
        COPY_NAME(stage_1_1a);
        break;
    case MUSIC_SHIBUYA_1B:
        COPY_NAME(stage_1_1b);
        break;
    case MUSIC_SHIBUYA_2A:
        COPY_NAME(stage_1_2a);
        break;
    case MUSIC_SHIBUYA_2B:
        COPY_NAME(stage_1_2b);
        break;
    case MUSIC_SHIBUYA_3A:
        COPY_NAME(stage_1_3a);
        break;
    case MUSIC_SHIBUYA_3B:
        COPY_NAME(stage_1_3b);
        break;
    case MUSIC_SHIBUYA_4A:
        COPY_NAME(stage_1_4a);
        break;
    case MUSIC_SHIBUYA_4B:
        COPY_NAME(stage_1_4b);
        break;
    case MUSIC_KOGANE_1A:
        COPY_NAME(stage_2_1a);
        break;
    case MUSIC_KOGANE_1B:
        COPY_NAME(stage_2_1b);
        break;
    case MUSIC_KOGANE_2A:
        COPY_NAME(stage_2_2a);
        break;
    case MUSIC_KOGANE_2B:
        COPY_NAME(stage_2_2b);
        break;
    case MUSIC_KOGANE_3A:
        COPY_NAME(stage_2_3a);
        break;
    case MUSIC_KOGANE_3B:
        COPY_NAME(stage_2_3b);
        break;
    case MUSIC_KOGANE_4A:
        COPY_NAME(stage_2_4a);
        break;
    case MUSIC_KOGANE_4B:
        COPY_NAME(stage_2_4b);
        break;
    case MUSIC_BENTEN_1A:
        COPY_NAME(stage_3_1a);
        break;
    case MUSIC_BENTEN_1B:
        COPY_NAME(stage_3_1b);
        break;
    case MUSIC_BENTEN_2A:
        COPY_NAME(stage_3_2a);
        break;
    case MUSIC_BENTEN_2B:
        COPY_NAME(stage_3_2b);
        break;
    case MUSIC_BENTEN_3A:
        COPY_NAME(stage_3_3a);
        break;
    case MUSIC_BENTEN_3B:
        COPY_NAME(stage_3_3b);
        break;
    case MUSIC_BENTEN_4A:
        COPY_NAME(stage_3_4a);
        break;
    case MUSIC_BENTEN_4B:
        COPY_NAME(stage_3_4b);
        break;
    case MUSIC_BENTEN_5A:
        COPY_NAME(stage_3_5a);
        break;
    case MUSIC_BENTEN_5B:
        COPY_NAME(stage_3_5b);
        break;
    case MUSIC_FINAL:
        COPY_NAME(stage_4_1a);
        break;
    case MUSIC_TRIAL_FIRST:
        COPY_NAME(trial_01);
        break;
    case MUSIC_TRIAL_FIRST + 1:
        COPY_NAME(trial_02);
        break;
    case MUSIC_TRIAL_FIRST + 2:
        COPY_NAME(trial_03);
        break;
    case MUSIC_TRIAL_FIRST + 3:
        COPY_NAME(trial_04);
        break;
    case MUSIC_TRIAL_FIRST + 4:
        COPY_NAME(trial_05);
        break;
    case MUSIC_TRIAL_FIRST + 5:
        COPY_NAME(trial_06);
        break;
    case MUSIC_TRIAL_FIRST + 6:
        COPY_NAME(trial_07);
        break;
    case MUSIC_TRIAL_FIRST + 7:
        COPY_NAME(trial_08);
        break;
    case MUSIC_TRIAL_FIRST + 8:
        COPY_NAME(trial_09);
        break;
    case MUSIC_TRIAL_FIRST + 9:
        COPY_NAME(trial_10);
        break;
    case MUSIC_TRIAL_FIRST + 10:
        COPY_NAME(trial_11);
        break;
    case MUSIC_TRIAL_FIRST + 11:
        COPY_NAME(trial_12);
        break;
    case MUSIC_TRIAL_FIRST + 12:
        COPY_NAME(trial_13);
        break;
    case MUSIC_TRIAL_FIRST + 13:
        COPY_NAME(trial_14);
        break;
    case MUSIC_TRIAL_FIRST + 14:
        COPY_NAME(trial_15);
        break;
    case MUSIC_TRIAL_EXTRA_FIRST:
        COPY_NAME(trial_16);
        break;
    case MUSIC_TRIAL_EXTRA_FIRST + 1:
        COPY_NAME(trial_17);
        break;
    case MUSIC_TRIAL_EXTRA_FIRST + 2:
        COPY_NAME(trial_18);
        break;
#if MUSIC_TRIAL_SLOTS == 21
    case MUSIC_TRIAL_EXTRA_FIRST + 3:
        COPY_NAME(trial_19);
        break;
    case MUSIC_TRIAL_EXTRA_FIRST + 4:
        COPY_NAME(trial_20);
        break;
    case MUSIC_TRIAL_EXTRA_FIRST + 5:
        COPY_NAME(trial_21);
        break;
#endif
    case MUSIC_PRACTICE_TITLE:
        COPY_NAME(pract_tn);
        break;
    case MUSIC_PRACTICE_FIRST:
        COPY_NAME(pract_01);
        break;
    case MUSIC_PRACTICE_FIRST + 1:
        COPY_NAME(pract_02);
        break;
    case MUSIC_PRACTICE_FIRST + 2:
        COPY_NAME(pract_03);
        break;
    case MUSIC_PRACTICE_FIRST + 3:
        COPY_NAME(pract_04);
        break;
    case MUSIC_PRACTICE_FIRST + 4:
        COPY_NAME(pract_05);
        break;
    case MUSIC_PRACTICE_FIRST + 5:
        COPY_NAME(pract_06);
        break;
    case MUSIC_PRACTICE_FIRST + 6:
        COPY_NAME(pract_07);
        break;
    case MUSIC_PRACTICE_FIRST + 7:
        COPY_NAME(pract_08);
        break;
    case MUSIC_PRACTICE_FIRST + 8:
        COPY_NAME(pract_09);
        break;
    case MUSIC_PRACTICE_FIRST + 9:
        COPY_NAME(pract_10);
        break;
    case MUSIC_PRACTICE_FIRST + 10:
        COPY_NAME(pract_11);
        break;
    case MUSIC_PRACTICE_FIRST + 11:
        COPY_NAME(pract_12);
        break;
    case MUSIC_PRACTICE_FIRST + 12:
        COPY_NAME(pract_13);
        break;
    case MUSIC_PRACTICE_FIRST + 13:
        COPY_NAME(pract_14);
        break;
    case MUSIC_PRACTICE_FIRST + 14:
        COPY_NAME(pract_15);
        break;
    case MUSIC_PRACTICE_FIRST + 15:
        COPY_NAME(pract_16);
        break;
    case MUSIC_PRACTICE_FIRST + 16:
        COPY_NAME(pract_17);
        break;
    case MUSIC_PRACTICE_FIRST + 17:
        COPY_NAME(pract_18);
        break;
#if MUSIC_TRIAL_SLOTS == 21
    case MUSIC_PRACTICE_FIRST + 18:
        COPY_NAME(pract_19);
        break;
    case MUSIC_PRACTICE_FIRST + 19:
        COPY_NAME(pract_20);
        break;
    case MUSIC_PRACTICE_FIRST + 20:
        COPY_NAME(pract_21);
        break;
#endif
    case MUSIC_CORN:
        COPY_NAME(corn_1);
        break;
    case MUSIC_CORN + 1:
        COPY_NAME(corn_2);
        break;
    case MUSIC_CORN + 2:
        COPY_NAME(corn_3);
        break;
    case MUSIC_COMBO:
        COPY_NAME(combo_1);
        break;
    case MUSIC_COMBO + 1:
        COPY_NAME(combo_2);
        break;
    case MUSIC_COMBO + 2:
        COPY_NAME(combo_3);
        break;
    case MUSIC_GARAM:
        COPY_NAME(garam_1);
        break;
    case MUSIC_GARAM + 1:
        COPY_NAME(garam_2);
        break;
    case MUSIC_GARAM + 2:
        COPY_NAME(garam_3);
        break;
    case MUSIC_YOYO:
        COPY_NAME(yoyo_1);
        break;
    case MUSIC_YOYO + 1:
        COPY_NAME(yoyo_2);
        break;
    case MUSIC_YOYO + 2:
        COPY_NAME(yoyo_3);
        break;
    case MUSIC_SODA:
        COPY_NAME(soda_1);
        break;
    case MUSIC_SODA + 1:
        COPY_NAME(soda_2);
        break;
    case MUSIC_SODA + 2:
        COPY_NAME(soda_3);
        break;
    case MUSIC_GUM:
        COPY_NAME(gum_1);
        break;
    case MUSIC_GUM + 1:
        COPY_NAME(gum_2);
        break;
    case MUSIC_GUM + 2:
        COPY_NAME(gum_3);
        break;
    case MUSIC_CUBE:
        COPY_NAME(cube_1);
        break;
    case MUSIC_CUBE + 1:
        COPY_NAME(cube_2);
        break;
    case MUSIC_CUBE + 2:
        COPY_NAME(cube_3);
        break;
    case MUSIC_BIS:
        COPY_NAME(bis_1);
        break;
    case MUSIC_BIS + 1:
        COPY_NAME(bis_2);
        break;
    case MUSIC_BIS + 2:
        COPY_NAME(bis_3);
        break;
    case MUSIC_SUGAR:
        COPY_NAME(suger_1);
        break;
    case MUSIC_SUGAR + 1:
        COPY_NAME(suger_2);
        break;
    case MUSIC_SUGAR + 2:
        COPY_NAME(suger_3);
        break;
    default:
        COPY_NAME(unknown);
        break;
    }
}
