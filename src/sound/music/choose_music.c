#include "sound/music.h"
#include "task/stage.h"
#include "sound/stream.h"
#include "task/scene.h"
#include "menu/garage_map.h"

void select_practice_title_music(void)
{
    select_music(MUSIC_PRACTICE_TITLE);
}

/* set music to the first or second of an area's two mixes, as area_mix says.
 * area_mix is never MIX_UNSET here: choose_stage_music replaces that first */
#define PICK_MIX(first, second)                                                \
    switch (driver->area_mix) {                                                \
    case MIX_FIRST:                                                            \
    case MIX_RETRY_FIRST:                                                      \
        music = first;                                                         \
        break;                                                                 \
    case MIX_SECOND:                                                           \
    case MIX_RETRY_SECOND:                                                     \
        music = second;                                                        \
        break;                                                                 \
    }

#if MUSIC_TRIAL_SLOTS > 18
#define EXTRA_TRIAL_SLOTS                                                      \
    case 18:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST + 3;                                   \
        break;                                                                 \
    case 19:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST + 4;                                   \
        break;                                                                 \
    case 20:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST + 5;                                   \
        break;
#else
#define EXTRA_TRIAL_SLOTS
#endif

#define PICK_TRIAL()                                                           \
    switch (slot) {                                                            \
    case 0:                                                                    \
        music = MUSIC_TRIAL_FIRST;                                             \
        break;                                                                 \
    case 1:                                                                    \
        music = MUSIC_TRIAL_FIRST + 1;                                         \
        break;                                                                 \
    case 2:                                                                    \
        music = MUSIC_TRIAL_FIRST + 2;                                         \
        break;                                                                 \
    case 3:                                                                    \
        music = MUSIC_TRIAL_FIRST + 3;                                         \
        break;                                                                 \
    case 4:                                                                    \
        music = MUSIC_TRIAL_FIRST + 4;                                         \
        break;                                                                 \
    case 5:                                                                    \
        music = MUSIC_TRIAL_FIRST + 5;                                         \
        break;                                                                 \
    case 6:                                                                    \
        music = MUSIC_TRIAL_FIRST + 6;                                         \
        break;                                                                 \
    case 7:                                                                    \
        music = MUSIC_TRIAL_FIRST + 7;                                         \
        break;                                                                 \
    case 8:                                                                    \
        music = MUSIC_TRIAL_FIRST + 8;                                         \
        break;                                                                 \
    case 9:                                                                    \
        music = MUSIC_TRIAL_FIRST + 9;                                         \
        break;                                                                 \
    case 10:                                                                   \
        music = MUSIC_TRIAL_FIRST + 10;                                        \
        break;                                                                 \
    case 11:                                                                   \
        music = MUSIC_TRIAL_FIRST + 11;                                        \
        break;                                                                 \
    case 12:                                                                   \
        music = MUSIC_TRIAL_FIRST + 12;                                        \
        break;                                                                 \
    case 13:                                                                   \
        music = MUSIC_TRIAL_FIRST + 13;                                        \
        break;                                                                 \
    case 14:                                                                   \
        music = MUSIC_TRIAL_FIRST + 14;                                        \
        break;                                                                 \
    case 15:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST;                                       \
        break;                                                                 \
    case 16:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST + 1;                                   \
        break;                                                                 \
    case 17:                                                                   \
        music = MUSIC_TRIAL_EXTRA_FIRST + 2;                                   \
        break;                                                                 \
        EXTRA_TRIAL_SLOTS                                                      \
    default:                                                                   \
        music = MUSIC_TRIAL_FIRST;                                             \
        break;                                                                 \
    }

/* set music to next while the retry music is selected. otherwise return
 * from choose_stage_music without selecting any */
#define REPLACE_RETRY_MUSIC_OR_RETURN(next)                                    \
    if (sound->music_group != MUSIC_GROUP_RETRY)                               \
        return;                                                                \
    music = next

/* select the music for the scene's stage group and area and the mission's
 * primary id. music_clock_step, the driver's ticks modulo STREAM_CLOCK_STEPS,
 * picks an area's mix when none is set. music_clock_step also picks the song
 * of a trial area or the tutorial */
void choose_stage_music(void)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    Scene *scene = (Scene *)find_task(TASK_SCENE);
#ifdef NONMATCHING
    /* the port gives music a value for a stage group with no case. it also
     * returns when a task is missing. the original does neither */
    int music = MUSIC_SHIBUYA_1A;
    unsigned side, slot;

    if (!driver || !sound || !scene) {
        return;
    }
#else
    int music;
    unsigned side, slot;
#endif

    sound->previous_stage = sound->music_stage;
    sound->previous_area = sound->music_area;
    sound->previous_set = sound->music_set;
    sound->music_stage = scene->selection.stage_group;
    sound->music_area = scene->selection.stage_index;
    sound->music_set = stage_primary_id();
    driver->music_clock_step = stream_clock_step(driver);
    side = driver->music_clock_step % 2;
    /* music_clock_step is below STREAM_CLOCK_STEPS. each slot below
     * STREAM_CLOCK_STEPS - MUSIC_TRIAL_SLOTS comes from two values of
     * music_clock_step, and each later slot from one */
    slot = driver->music_clock_step % MUSIC_TRIAL_SLOTS;
    if (sound->music_stage != sound->previous_stage ||
        sound->music_area != sound->previous_area) {
        driver->area_mix = MIX_UNSET;
    }
    switch (driver->area_mix) {
    case MIX_UNSET:
        switch (side) {
        case 0:
            driver->area_mix = MIX_FIRST;
            break;
        case 1:
            driver->area_mix = MIX_SECOND;
            break;
        }
        break;
    }

    switch (sound->music_set) {
    case SET_STAGE:
        /* @bug a stage group outside these six, as STAGE_EXTRA is, leaves
         * music uninitialized in the original */
        switch (sound->music_stage) {
        case STAGE_SHIBUYA:
            switch (sound->music_area) {
            case 0:
                PICK_MIX(MUSIC_SHIBUYA_1A, MUSIC_SHIBUYA_1B);
                break;
            case 1:
                PICK_MIX(MUSIC_SHIBUYA_2A, MUSIC_SHIBUYA_2B);
                break;
            case 2:
                PICK_MIX(MUSIC_SHIBUYA_3A, MUSIC_SHIBUYA_3B);
                break;
            case 3:
                PICK_MIX(MUSIC_SHIBUYA_4A, MUSIC_SHIBUYA_4B);
                break;
            case SHIBUYA_TUTORIAL:
                switch (slot) {
                case 0:
                    music = MUSIC_PRACTICE_FIRST;
                    break;
                case 1:
                    music = MUSIC_PRACTICE_FIRST + 1;
                    break;
                case 2:
                    music = MUSIC_PRACTICE_FIRST + 2;
                    break;
                case 3:
                    music = MUSIC_PRACTICE_FIRST + 3;
                    break;
                case 4:
                    music = MUSIC_PRACTICE_FIRST + 4;
                    break;
                case 5:
                    music = MUSIC_PRACTICE_FIRST + 5;
                    break;
                case 6:
                    music = MUSIC_PRACTICE_FIRST + 6;
                    break;
                case 7:
                    music = MUSIC_PRACTICE_FIRST + 7;
                    break;
                case 8:
                    music = MUSIC_PRACTICE_FIRST + 8;
                    break;
                case 9:
                    music = MUSIC_PRACTICE_FIRST + 9;
                    break;
                case 10:
                    music = MUSIC_PRACTICE_FIRST + 10;
                    break;
                case 11:
                    music = MUSIC_PRACTICE_FIRST + 11;
                    break;
                case 12:
                    music = MUSIC_PRACTICE_FIRST + 12;
                    break;
                case 13:
                    music = MUSIC_PRACTICE_FIRST + 13;
                    break;
                case 14:
                    music = MUSIC_PRACTICE_FIRST + 14;
                    break;
                case 15:
                    /* @bug slot 15 takes slot 14's entry, so the tutorial
                     * never selects MUSIC_PRACTICE_FIRST + 15 */
                    music = MUSIC_PRACTICE_FIRST + 14;
                    break;
                case 16:
                    music = MUSIC_PRACTICE_FIRST + 16;
                    break;
                case 17:
                    music = MUSIC_PRACTICE_FIRST + 17;
                    break;
#if MUSIC_TRIAL_SLOTS > 18
                case 18:
                    music = MUSIC_PRACTICE_FIRST + 18;
                    break;
                case 19:
                    music = MUSIC_PRACTICE_FIRST + 19;
                    break;
                case 20:
                    music = MUSIC_PRACTICE_FIRST + 20;
                    break;
#endif
                default:
                    music = MUSIC_PRACTICE_FIRST;
                    break;
                }
                break;
            case TOKYO_JET_GRAFFITI:
            case TOKYO_JET_TECHNIQUE:
            case TOKYO_JET_CRUSH:
                PICK_TRIAL();
                break;
            default:
                music = MUSIC_SHIBUYA_1A;
                break;
            }
            break;
        case STAGE_KOGANE:
            switch (sound->music_area) {
            case 0:
                PICK_MIX(MUSIC_KOGANE_1A, MUSIC_KOGANE_1B);
                break;
            case 1:
                PICK_MIX(MUSIC_KOGANE_2A, MUSIC_KOGANE_2B);
                break;
            case 2:
                PICK_MIX(MUSIC_KOGANE_3A, MUSIC_KOGANE_3B);
                break;
            case 3:
                PICK_MIX(MUSIC_KOGANE_4A, MUSIC_KOGANE_4B);
                break;
            case 4:
                if (sound->music_id == MUSIC_BENTEN_5A ||
                    sound->music_id == MUSIC_BENTEN_5B) {
                    return;
                }
                PICK_MIX(MUSIC_BENTEN_5A, MUSIC_BENTEN_5B);
                break;
            case TOKYO_JET_GRAFFITI:
            case TOKYO_JET_TECHNIQUE:
            case TOKYO_JET_CRUSH:
                PICK_TRIAL();
                break;
            default:
                music = MUSIC_SHIBUYA_1A;
                break;
            }
            break;
        case STAGE_BENTEN:
            switch (sound->music_area) {
            case 0:
                PICK_MIX(MUSIC_BENTEN_1A, MUSIC_BENTEN_1B);
                break;
            case 1:
                PICK_MIX(MUSIC_BENTEN_2A, MUSIC_BENTEN_2B);
                break;
            case 2:
                PICK_MIX(MUSIC_BENTEN_3A, MUSIC_BENTEN_3B);
                break;
            case 3:
                PICK_MIX(MUSIC_BENTEN_4A, MUSIC_BENTEN_4B);
                break;
            case 4:
                if (sound->music_id == MUSIC_BENTEN_5A ||
                    sound->music_id == MUSIC_BENTEN_5B) {
                    return;
                }
                PICK_MIX(MUSIC_BENTEN_5A, MUSIC_BENTEN_5B);
                break;
            case TOKYO_JET_GRAFFITI:
            case TOKYO_JET_TECHNIQUE:
            case TOKYO_JET_CRUSH:
                PICK_TRIAL();
                break;
            default:
                music = MUSIC_BENTEN_1A;
                break;
            }
            break;
        case STAGE_FINAL:
            music = MUSIC_FINAL;
            break;
        case STAGE_BANTAM:
            switch (sound->music_area) {
            case 0:
                PICK_MIX(MUSIC_BANTAM_A, MUSIC_BANTAM_B);
                break;
            case GRIND_JET_GRAFFITI:
            case GRIND_JET_TECHNIQUE:
            case GRIND_JET_CRUSH:
                PICK_TRIAL();
                break;
            default:
                music = MUSIC_BANTAM_A;
                break;
            }
            break;
        case STAGE_GRIND_SQUARE:
            switch (sound->music_area) {
            case 0:
                PICK_MIX(MUSIC_GRIND_SQUARE_A, MUSIC_GRIND_SQUARE_B);
                break;
            case GRIND_JET_GRAFFITI:
            case GRIND_JET_TECHNIQUE:
            case GRIND_JET_CRUSH:
                PICK_TRIAL();
                break;
            default:
                music = MUSIC_GRIND_SQUARE_A;
                break;
            }
            break;
        }
        break;
    case SET_CORN_1:
        music = MUSIC_CORN;
        break;
    case SET_CORN_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_CORN + 1);
        break;
    case SET_CORN_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_CORN + 2);
        break;
    case SET_COMBO_1:
        music = MUSIC_COMBO;
        break;
    case SET_COMBO_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_COMBO + 1);
        break;
    case SET_COMBO_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_COMBO + 2);
        break;
    case SET_GARAM_1:
        music = MUSIC_GARAM;
        break;
    case SET_GARAM_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_GARAM + 1);
        break;
    case SET_GARAM_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_GARAM + 2);
        break;
    case SET_YOYO:
        music = MUSIC_YOYO;
        break;
    case SET_SODA:
        music = MUSIC_SODA;
        break;
    case SET_GUM_1:
        music = MUSIC_GUM;
        break;
    case SET_GUM_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_GUM + 1);
        break;
    case SET_GUM_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_GUM + 2);
        break;
    case SET_CUBE_1:
        music = MUSIC_CUBE;
        break;
    case SET_CUBE_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_CUBE + 1);
        break;
    case SET_CUBE_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_CUBE + 2);
        break;
    case SET_BIS_1:
        music = MUSIC_BIS;
        break;
    case SET_BIS_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_BIS + 1);
        break;
    case SET_BIS_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_BIS + 2);
        break;
    case SET_SUGAR_1:
        music = MUSIC_SUGAR;
        break;
    case SET_SUGAR_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_SUGAR + 1);
        break;
    case SET_SUGAR_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_SUGAR + 2);
        break;
    case SET_POTS_1:
        music = MUSIC_POTS;
        break;
    case SET_POTS_2:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_POTS + 1);
        break;
    case SET_POTS_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_POTS + 2);
        break;
    case SET_COMBO_AND_CUBE_1:
        music = MUSIC_COMBO_AND_CUBE;
        break;
    case SET_COMBO_AND_CUBE_2:
        music = MUSIC_COMBO_AND_CUBE + 1;
        break;
    case SET_COMBO_AND_CUBE_3:
        REPLACE_RETRY_MUSIC_OR_RETURN(MUSIC_COMBO_AND_CUBE + 2);
        break;
    default:
        music = MUSIC_SHIBUYA_1A;
        break;
    }
    select_music(music);
}
