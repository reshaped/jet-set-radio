/* select_music restarts an entry that is already selected, so the selectors
 * here test the current entry first. the garage, save and graffiti selectors
 * share MUSIC_GARAGE, which plays on from one to the next */
#include "sound/music.h"
#include "sound/stream.h"

void select_demo_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    find_task(SOUND_DRIVER_TASK);
    if (sound->music_id != MUSIC_DEMO) {
        select_music(MUSIC_DEMO);
    }
}

void select_garage_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    find_task(SOUND_DRIVER_TASK);
    if (sound->music_id != MUSIC_GARAGE) {
        select_music(MUSIC_GARAGE);
    }
}

/* step the area's mix as select_retry_music does. in the retry group, leave
 * the mix as it is: select_retry_music stepped it when it selected the retry
 * music */
void reset_pause_quit_sound(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    reset_effect_ports();
    select_localized_stream_track(-1);
    if (sound->music_group != MUSIC_GROUP_RETRY) {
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
}

void select_ending_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    reset_effect_ports();
    select_localized_stream_track(-1);
    if (sound->music_id != MUSIC_ENDING) {
        select_music(MUSIC_ENDING);
    }
}

void transition_music_hook(void)
{
}

void select_card_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound->music_id == MUSIC_TITLE) {
        select_music(MUSIC_GARAGE);
    }
}

void select_save_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound->music_id != MUSIC_GARAGE) {
        select_music(MUSIC_GARAGE);
    }
}

void stop_options_music(void)
{
    find_task(SOUND_TASK);
    stop_music();
}

void stop_graffiti_music(void)
{
    find_task(SOUND_TASK);
    stop_music();
}

void select_graffiti_music(void)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound->music_id != MUSIC_GARAGE) {
        select_music(MUSIC_GARAGE);
    }
}

void stop_music(void)
{
    find_task(SOUND_TASK);
    select_music(MUSIC_STOP);
}

void reset_music_effects(void)
{
    reset_effects();
}
