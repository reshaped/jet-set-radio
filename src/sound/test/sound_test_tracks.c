#include "sound/sound_test.h"

void sound_test_songs(SoundTest *test, int *first, int *second, int *third)
{
    *first = -1;
    *second = -1;
    *third = -1;
    switch (test->music_id) {
    case MUSIC_TITLE:
        *first = 5;
        break;
    case MUSIC_DEMO_INTRO:
        *first = 16;
        break;
    case MUSIC_ENDING:
        *first = 11;
        break;
    case MUSIC_SHIBUYA_1A:
        *first = 0;
        *second = 3;
        *third = 2;
        break;
    case MUSIC_SHIBUYA_1B:
        *first = 0;
        *second = 2;
        *third = 3;
        break;
    case MUSIC_SHIBUYA_2A:
        *first = 1;
        *second = 2;
        *third = 3;
        break;
    case MUSIC_SHIBUYA_2B:
        *first = 1;
        *second = 3;
        *third = 2;
        break;
    case MUSIC_SHIBUYA_3A:
        *first = 4;
        *second = 0;
        *third = 5;
        break;
    case MUSIC_SHIBUYA_3B:
        *first = 4;
        *second = 5;
        *third = 0;
        break;
    case MUSIC_SHIBUYA_4A:
        *first = 5;
        *second = 1;
        *third = 4;
        break;
    case MUSIC_SHIBUYA_4B:
        *first = 5;
        *second = 4;
        *third = 1;
        break;
    case MUSIC_KOGANE_1A:
        *first = 6;
        *second = 8;
        *third = 9;
        break;
    case MUSIC_KOGANE_1B:
        *first = 6;
        *second = 9;
        *third = 8;
        break;
    case MUSIC_KOGANE_2A:
        *first = 10;
        *second = 8;
        *third = 6;
        break;
    case MUSIC_KOGANE_2B:
        *first = 10;
        *second = 6;
        *third = 8;
        break;
    case MUSIC_KOGANE_3A:
        *first = 7;
        *second = 9;
        *third = 11;
        break;
    case MUSIC_KOGANE_3B:
        *first = 7;
        *second = 11;
        *third = 9;
        break;
    case MUSIC_KOGANE_4A:
        *first = 11;
        *second = 7;
        *third = 10;
        break;
    case MUSIC_KOGANE_4B:
        *first = 11;
        *second = 10;
        *third = 7;
        break;
    case MUSIC_BENTEN_1A:
        *first = 12;
        *second = 15;
        *third = 16;
        break;
    case MUSIC_BENTEN_1B:
        *first = 12;
        *second = 16;
        *third = 15;
        break;
    case MUSIC_BENTEN_2A:
        *first = 17;
        *second = 16;
        *third = 12;
        break;
    case MUSIC_BENTEN_2B:
        *first = 17;
        *second = 12;
        *third = 16;
        break;
    case MUSIC_BENTEN_3A:
        *first = 14;
        *second = 17;
        *third = 13;
        break;
    case MUSIC_BENTEN_3B:
        *first = 14;
        *second = 13;
        *third = 17;
        break;
    case MUSIC_BENTEN_4A:
        *first = 13;
        *second = 15;
        *third = 14;
        break;
    case MUSIC_BENTEN_4B:
        *first = 13;
        *second = 14;
        *third = 15;
        break;
    case MUSIC_BENTEN_5A:
        *first = 7;
        *second = 5;
        *third = 17;
        break;
    case MUSIC_BENTEN_5B:
        *first = 4;
        *second = 6;
        *third = 13;
        break;
    case MUSIC_FINAL:
        *first = 18;
        break;
    case MUSIC_TRIAL_FIRST:
    case MUSIC_CORN:
    case MUSIC_CORN + 1:
    case MUSIC_CORN + 2:
        *first = 3;
        break;
    case MUSIC_TRIAL_FIRST + 1:
    case MUSIC_COMBO:
    case MUSIC_COMBO + 1:
    case MUSIC_COMBO + 2:
        *first = 2;
        break;
    case MUSIC_TRIAL_FIRST + 2:
    case MUSIC_GARAM:
    case MUSIC_GARAM + 1:
    case MUSIC_GARAM + 2:
        *first = 12;
        break;
    case MUSIC_TRIAL_FIRST + 3:
    case MUSIC_YOYO:
    case MUSIC_YOYO + 1:
    case MUSIC_YOYO + 2:
        *first = 0;
        break;
    case MUSIC_TRIAL_FIRST + 4:
    case MUSIC_SODA:
    case MUSIC_SODA + 1:
    case MUSIC_SODA + 2:
        *first = 1;
        break;
    case MUSIC_TRIAL_FIRST + 5:
    case MUSIC_GUM:
    case MUSIC_GUM + 1:
    case MUSIC_GUM + 2:
        *first = 8;
        break;
    case MUSIC_TRIAL_FIRST + 6:
    case MUSIC_CUBE:
    case MUSIC_CUBE + 1:
    case MUSIC_CUBE + 2:
        *first = 10;
        break;
    case MUSIC_TRIAL_FIRST + 7:
    case MUSIC_BIS:
    case MUSIC_BIS + 1:
    case MUSIC_BIS + 2:
        *first = 9;
        break;
    case MUSIC_TRIAL_FIRST + 8:
    case MUSIC_SUGAR:
    case MUSIC_SUGAR + 1:
    case MUSIC_SUGAR + 2:
        *first = 14;
        break;
    case MUSIC_TRIAL_FIRST + 9:
        *first = 4;
        break;
    case MUSIC_TRIAL_FIRST + 10:
        *first = 6;
        break;
    case MUSIC_TRIAL_FIRST + 11:
        *first = 7;
        break;
    case MUSIC_TRIAL_FIRST + 12:
        *first = 13;
        break;
    case MUSIC_TRIAL_FIRST + 14:
        *first = 17;
        break;
    }
}
