#include <assert.h>
#include "sound/playback.h"
#include "sound/stream.h"
#include "sound/effect_banks.h"

MusicEntry music_entries[MUSIC_ENTRY_COUNT];

AudioPort shot_ports[SOUND_PORT_COUNT], midi_ports[SOUND_PORT_COUNT];
StreamPort streams[STREAM_PORT_COUNT];
int sound_result;
static int shot_stops, midi_stops, stream_pauses, stream_stops;
static SDHANDLE shot_handle, midi_handle;
static struct _adx_talk {
    int status;
} stream_handle;
static SoundTask sound;

Task *find_task(int id)
{
    assert(id == SOUND_TASK);
    return &sound.task;
}

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}
int sdShotStop(SDSHOT handle)
{
    assert(handle == &shot_handle);
    return ++shot_stops;
}
int sdMidiStop(SDMIDI handle)
{
    assert(handle == &midi_handle);
    return ++midi_stops;
}
int sdMidiContinue(SDMIDI handle)
{
    assert(handle == &midi_handle);
    return 0;
}
void ADXT_Stop(ADXT handle)
{
    assert(handle == &stream_handle);
    stream_stops++;
}
void ADXT_Pause(ADXT handle, int value)
{
    assert(handle == &stream_handle && value == 0);
    stream_pauses++;
}

static void test_shared_shots(void)
{
    /* the pair shares shot ports 3 and 4 */
    PlaybackInfo info = {
        .format = FORMAT_SHOT, .group = PORT_SHOT_PAIR_3_4, .auto_delete = 1};
    SoundEffect a = {.info = &info, .playing = 1};
    SoundEffect b = {.info = &info, .protect_port = 1};
    SoundEffect c = {.info = &info};
    SoundEffect d = {.info = &info};
    shot_ports[3].handle = &shot_handle;
    assign_effect_port(&a);
    assign_effect_port(&b);
    assert(a.shot == &shot_ports[3] && b.shot == &shot_ports[4]);
    assign_effect_port(&c);
    assert(shot_stops == 1 && !a.shot && !a.playing && a.finished &&
           a.interrupted);
    assert((a.task.flags & TASK_DELETE) && c.shot->owner == &c);
    assign_effect_port(&d);
    assert(!d.shot && shot_stops == 1 && b.shot->owner == &b);
    release_effect_port(&c);
    assert(!c.shot && !shot_ports[3].owner && shot_stops == 2);
    assign_effect_port(&d);
    assert(d.shot == &shot_ports[3]);
    release_effect_port(&d);
    shot_ports[4].owner = 0;
}

static void test_midi_and_stream(void)
{
    PlaybackInfo music = {.format = FORMAT_MIDI, .group = PORT_MIDI_PAIR_1_2};
    PlaybackInfo voice = {.format = FORMAT_STREAM, .group = PORT_STREAM_EFFECT};
    SoundEffect a = {.info = &music}, b = {.info = &voice},
                c = {.info = &voice};
    midi_ports[1].handle = &midi_handle;
    streams[STREAM_EFFECTS].handle = &stream_handle;
    assign_effect_port(&a);
    assert(a.midi == &midi_ports[1]);
    release_effect_port(&a);
    assert(!a.midi && !midi_ports[1].owner && midi_stops == 1);
    assign_effect_port(&b);
    assign_effect_port(&c);
    assert(!b.stream && b.interrupted && !b.task.flags);
    assert(stream_stops == 1 && !stream_pauses &&
           streams[STREAM_EFFECTS].owner == &c);
    release_effect_port(&c);
    assert(!c.stream && !streams[STREAM_EFFECTS].owner && stream_stops == 2 &&
           stream_pauses == 1);
}

static void test_preset(void)
{
    int i;
    for (i = 0; i <= 16; ++i) {
        set_sound_preset(i);
        assert(sound.preset == i && current_preset == i);
        assert(fixed_track_volume == localized_track_volume &&
               stream_effect_min == -280);
        if (i == 0) {
            assert(music_volume == -999 && localized_track_volume == -999);
        }
        if (i == 8) {
            assert(effect_volume_max == 127 && stream_effect_max == 0 &&
                   music_volume == -50);
        }
        if (i == 16) {
            assert(effect_volume_max == -127 && effect_volume_min == -127 &&
                   stream_effect_max == -999);
        }
    }
}

static void test_playlist(void)
{
    MusicClip first = {.file = 3}, last = {.file = 71};
    SoundDriver driver = {0};
    int i;

    music_entries[MUSIC_GARAGE] = (MusicEntry){&first, MUSIC_FILENAME, 0};
    music_entries[MUSIC_STAGE_RESULT] = (MusicEntry){&last, MUSIC_AFS_ALT, 1};
    driver.music_id = MUSIC_GARAGE;
    reset_playlist(&driver);
    assert(driver.clip == &first && driver.tracks[0] == first.file);
    assert(driver.music_mode == MUSIC_FILENAME && !driver.ignore_buffer_limit);
    driver.tracks[1] = first.file;
    driver.music_id = MUSIC_STAGE_RESULT;
    reset_playlist(&driver);
    assert(driver.clip == &last && driver.tracks[0] == last.file);
    assert(driver.music_mode == MUSIC_AFS_ALT && driver.ignore_buffer_limit);
    for (i = 1; i < MUSIC_HISTORY; ++i) {
        assert(driver.tracks[i] == -1);
    }
}

static int status_error;
int sdShotGetStat(SDSHOT handle, PortStatus *status)
{
    assert(handle == &shot_handle);
    if (!status_error) {
        status->flags = PORT_FLAG_PLAY;
    }
    return status_error;
}

int sdMidiGetStat(SDMIDI handle, PortStatus *status)
{
    assert(handle == &midi_handle);
    if (!status_error) {
        status->flags = PORT_FLAG_PAUSE;
    }
    return status_error;
}

int ADXT_GetStat(ADXT handle)
{
    assert(handle == &stream_handle);
    return handle->status;
}

static void test_status(void)
{
    PlaybackInfo info = {.play_limit = -1};
    AudioPort shot = {.handle = &shot_handle};
    AudioPort sequence = {.handle = &midi_handle};
    SoundEffect effect = {.info = &info,
                          .shot = &shot,
                          .midi = &sequence,
                          .playing = 1,
                          .bank = BANK_STAGE_MIDI};
    assert(poll_effect_status(&effect) == PORT_PLAYING);
    info.format = FORMAT_MIDI;
    assert(poll_effect_status(&effect) == PORT_PAUSED);
#ifdef NONMATCHING
    status_error = -7;
    assert(poll_effect_status(&effect) == PORT_READY && sound_result == -7);
    info.format = FORMAT_SHOT;
    assert(poll_effect_status(&effect) == PORT_READY && sound_result == -7);
#endif
}

int main(void)
{
    test_status();
    test_playlist();
    test_shared_shots();
    test_midi_and_stream();
    test_preset();
    return 0;
}
