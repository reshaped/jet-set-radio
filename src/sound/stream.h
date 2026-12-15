#ifndef JGR_STREAM_H
#define JGR_STREAM_H

#include "sound/adx.h"
#include "sound/music.h"
#include "sound/effects.h"

enum { SOUND_DRIVER_TASK = 664 };

/* tracks holds up to MUSIC_HISTORY of the music files queued. a MUSIC_ROLLING
 * playlist keeps MUSIC_LOOKAHEAD files queued in ADX. queue_stream and
 * start_stream take names of up to STREAM_NAME_MAX bytes */
enum { MUSIC_HISTORY = 16, MUSIC_LOOKAHEAD = 5, STREAM_NAME_MAX = 12 };

enum StreamSource { STREAM_FILENAME, STREAM_AFS, STREAM_QUEUE };
enum TrackState { TRACK_IDLE = -1, TRACK_START, TRACK_PLAY, TRACK_RELEASE };

/* how start_music plays a playlist. MUSIC_ROLLING keeps MUSIC_LOOKAHEAD clips
 * queued, and MUSIC_LOOP queues them all and loops. the other four play the
 * first clip alone, by name or by AFS entry. each _ALT mode plays as its pair
 * does */
enum MusicMode {
    MUSIC_OFF = -1,
    MUSIC_ROLLING,
    MUSIC_LOOP,
    MUSIC_FILENAME,
    MUSIC_AFS,
    MUSIC_FILENAME_ALT,
    MUSIC_AFS_ALT
};

/* which of an area's A and B playlists choose_stage_music plays. from MIX_UNSET
 * it picks one by the tick's parity, and a new district or area unsets it.
 * reset_pause_quit_sound swaps a first pick and unsets a swapped one */
enum AreaMix {
    MIX_UNSET,
    MIX_FIRST,
    MIX_SECOND,
    MIX_RETRY_SECOND,
    MIX_RETRY_FIRST
};

/* music_entries' indexes. A and B are an area's two playlists. each
 * enumerator from MUSIC_CORN to MUSIC_SUGAR starts three consecutive
 * playlists. so does each from MUSIC_RESULT_CORN to MUSIC_RESULT_SUGAR, and
 * each from MUSIC_POTS to MUSIC_RESULT_COMBO_AND_CUBE */
enum MusicId {
    MUSIC_STOP = -1,
    MUSIC_TITLE,
    MUSIC_GARAGE,
    MUSIC_DEMO_INTRO,
    MUSIC_DEMO,
    MUSIC_ENDING,
    MUSIC_SHIBUYA_1A,
    MUSIC_SHIBUYA_1B,
    MUSIC_SHIBUYA_2A,
    MUSIC_SHIBUYA_2B,
    MUSIC_SHIBUYA_3A,
    MUSIC_SHIBUYA_3B,
    MUSIC_SHIBUYA_4A,
    MUSIC_SHIBUYA_4B,
    MUSIC_KOGANE_1A,
    MUSIC_KOGANE_1B,
    MUSIC_KOGANE_2A,
    MUSIC_KOGANE_2B,
    MUSIC_KOGANE_3A,
    MUSIC_KOGANE_3B,
    MUSIC_KOGANE_4A,
    MUSIC_KOGANE_4B,
    MUSIC_BENTEN_1A,
    MUSIC_BENTEN_1B,
    MUSIC_BENTEN_2A,
    MUSIC_BENTEN_2B,
    MUSIC_BENTEN_3A,
    MUSIC_BENTEN_3B,
    MUSIC_BENTEN_4A,
    MUSIC_BENTEN_4B,
    MUSIC_BENTEN_5A,
    MUSIC_BENTEN_5B,
    MUSIC_FINAL,
    MUSIC_TRIAL_FIRST,
    MUSIC_CORN = 47,
    MUSIC_COMBO = 50,
    MUSIC_GARAM = 53,
    MUSIC_YOYO = 56,
    MUSIC_SODA = 59,
    MUSIC_GUM = 62,
    MUSIC_CUBE = 65,
    MUSIC_BIS = 68,
    MUSIC_SUGAR = 71,
    MUSIC_RESULT_INTRO = 74,
    MUSIC_RESULT_A,
    MUSIC_RESULT_B,
    MUSIC_RESULT_FIRST,
    MUSIC_RESULT_CORN = 92,
    MUSIC_RESULT_COMBO = 95,
    MUSIC_RESULT_GARAM = 98,
    MUSIC_RESULT_YOYO = 101,
    MUSIC_RESULT_SODA = 104,
    MUSIC_RESULT_GUM = 107,
    MUSIC_RESULT_CUBE = 110,
    MUSIC_RESULT_BIS = 113,
    MUSIC_RESULT_SUGAR = 116,
    MUSIC_RETRY = 119,
    MUSIC_BANTAM_A,
    MUSIC_BANTAM_B,
    MUSIC_GRIND_SQUARE_A,
    MUSIC_GRIND_SQUARE_B,
    MUSIC_POTS = 124,
    MUSIC_COMBO_AND_CUBE = 127,
    MUSIC_RESULT_POTS = 130,
    MUSIC_RESULT_COMBO_AND_CUBE = 133,
    MUSIC_JUKEBOX_FALLBACK = 136,
    MUSIC_JUKEBOX_FIRST,
    MUSIC_JUKEBOX_LAST = MUSIC_JUKEBOX_FIRST + JUKEBOX_TRACKS - 1
};

/* resolve_music_group's group for each playlist. apply_stream_levels sets the
 * stream volumes by group, and some selectors test it */
enum MusicGroup {
    MUSIC_GROUP_OFF = -1,
    MUSIC_GROUP_TITLE,
    MUSIC_GROUP_GARAGE,
    MUSIC_GROUP_FIRST,
    MUSIC_GROUP_SECOND,
    MUSIC_GROUP_TRIAL,
    MUSIC_GROUP_CORN,
    MUSIC_GROUP_COMBO,
    MUSIC_GROUP_GARAM,
    MUSIC_GROUP_YOYO,
    MUSIC_GROUP_SODA,
    MUSIC_GROUP_GUM,
    MUSIC_GROUP_CUBE,
    MUSIC_GROUP_BIS,
    MUSIC_GROUP_SUGAR,
    MUSIC_GROUP_RESULT,
    MUSIC_GROUP_TRIAL_RESULT,
    MUSIC_GROUP_RETRY = 25,
    MUSIC_GROUP_DEMO,
    MUSIC_GROUP_ENDING,
    MUSIC_GROUP_POTS,
    MUSIC_GROUP_COMBO_AND_CUBE,
    MUSIC_GROUP_JUKEBOX = 32
};

/* the voice stream's mode. localized and fixed tracks both play on
 * streams[STREAM_VOICE], and starting either stops the other */
enum { STREAM_LOCALIZED, STREAM_FIXED, STREAM_OFF };

/* a stream file, by name, or for STREAM_AFS by partition and entry id */
typedef struct {
    int partition, id;
    char name[16];
} StreamFile;

/* return &base[id]. ((id << 1) + id) * 8 is id * 24, a StreamFile's size in
 * bytes */
static inline StreamFile *stream_file(StreamFile *base, int id)
{
    return (StreamFile *)((char *)base + ((id << 1) + (unsigned)id) * 8);
}

typedef struct MusicClip MusicClip;
struct MusicClip {
    int file; /* the clip's index in music_files */
    /* a list of one link: the next clip, or null at the playlist's end */
    MusicClip *next[1];
};

/* a playlist: its first clip and its MusicMode. ignore_buffer_limit lets disc
 * reads go on while the music's buffer runs low */
typedef struct {
    MusicClip *first;
    int mode, ignore_buffer_limit;
} MusicEntry;

/* music_files holds the music's files, and stream_files the fixed voice
 * tracks'. japanese_files and localized_files hold the localized tracks', for
 * Japanese and the other languages. japanese_files has 127 entries,
 * localized_files 37 and stream_files 184 */
extern StreamFile music_files[], japanese_files[], localized_files[],
    stream_files[];
/* language_files[language] is the active language's localized table */
extern StreamFile *language_files[];

/* the trial songs: MUSIC_TRIAL_COUNT from MUSIC_TRIAL_FIRST, then
 * MUSIC_TRIAL_EXTRA_COUNT more from MUSIC_TRIAL_EXTRA_FIRST. MUSIC_TRIAL_SLOTS
 * counts them all, one for each slot choose_stage_music picks among. the
 * Japanese and European releases have three more than the US. each extra song
 * has a result playlist, and every song a practice playlist */
#if defined(JGR_EU) || defined(JGR_JP)
#define MUSIC_TRIAL_SLOTS 21
#else
#define MUSIC_TRIAL_SLOTS 18
#endif

enum {
    MUSIC_TRIAL_COUNT = MUSIC_CORN - MUSIC_TRIAL_FIRST,
    MUSIC_TRIAL_EXTRA_COUNT = MUSIC_TRIAL_SLOTS - MUSIC_TRIAL_COUNT,
    MUSIC_TRIAL_EXTRA_FIRST = MUSIC_JUKEBOX_LAST + 1,
    MUSIC_RESULT_EXTRA_FIRST =
        MUSIC_TRIAL_EXTRA_FIRST + MUSIC_TRIAL_EXTRA_COUNT,
    MUSIC_PRACTICE_TITLE = MUSIC_RESULT_EXTRA_FIRST + MUSIC_TRIAL_EXTRA_COUNT,
    MUSIC_PRACTICE_FIRST,
    MUSIC_DEMO_32 = MUSIC_PRACTICE_FIRST + MUSIC_TRIAL_SLOTS,
    MUSIC_STAGE_RESULT,
    MUSIC_ENTRY_COUNT
};

/* indexed by MusicId */
extern MusicEntry music_entries[MUSIC_ENTRY_COUNT];

/* what read_stream_state last read of a port. status is an ADX_ state.
 * has_time_sample is 1 when sample and remaining place the stream in its clip,
 * and 0 when not. reset_stream sets it to -1. sample and remaining count
 * samples */
typedef struct {
    int state, status, has_time_sample, sample, remaining, volume;
    int left_pan, right_pan;
    float reserved[4];
} StreamState;

/* the steps of the sound driver's clock, which advances once a tick. the clock
 * counts 30 steps in PAL50 too, where a second is 25 ticks */
#define STREAM_CLOCK_STEPS 30

typedef struct {
    Task task;
    /* mode is the voice stream's, and music_mode the playlist's MusicMode */
    int mode, music_pending, localized_state, fixed_state, music_mode;
    int music_group, area_mix, music_id, localized_track, fixed_track;
    int tracks[MUSIC_HISTORY]; /* music files queued, oldest first, then -1 */
    int queued_tracks, ignore_buffer_limit;
    /* ticks counts the driver's updates. each update also advances
     * stirred_step by one, modulo STREAM_CLOCK_STEPS. adjust_stream_timer adds
     * ticks % STREAM_CLOCK_STEPS to it on any pad press. nothing else reads
     * stirred_step */
    unsigned ticks, stirred_step;
    /* stream_clock_step's value when choose_stage_music last ran. its parity
     * picks the mix, and its value the trial song */
    unsigned music_clock_step;
    int previous_disabled, disabled, previous_paused, paused;
    StreamState music, voice;
    StreamPort *music_port, *voice_port;
    MusicClip *clip;
} SoundDriver;

/* driver->ticks % STREAM_CLOCK_STEPS, a clock of updates rather than of ADX
 * time */
unsigned stream_clock_step(SoundDriver *driver);
/* start driver->music_id's playlist at its first clip, and take its mode.
 * music_id must index music_entries */
void reset_playlist(SoundDriver *driver);

/* queue_stream and start_stream return 1 once they give ADX the file. for a
 * null port or file they return 0. they refuse a name longer than
 * STREAM_NAME_MAX bytes, and return its length. start_stream checks a name only
 * for STREAM_FILENAME, and returns 0 for an unknown source */
int queue_stream(StreamPort *port, StreamFile *file);
/* set the port's seamless loop flag to loop: 1 loops the seamless queue, and
 * 0 plays it once. it returns 0 for a null port and 1 otherwise */
int set_stream_queue_loop(StreamPort *port, int loop);
/* STREAM_QUEUE plays the files queue_stream queued, and still needs a file */
int start_stream(StreamPort *port, StreamFile *file, int source);
/* queue the clip after driver->clip and make it the current clip. it returns 1
 * whether or not ADX takes it, and 0 at the playlist's end */
int queue_next_clip(SoundDriver *driver);

/* each returns 1 once it acts and 0 for a null port. pause_stream takes 1 to
 * pause and 0 to resume, and returns 0 for any other */
int stop_stream_port(StreamPort *port);
int pause_stream(StreamPort *port, unsigned paused);
/* neither checks port for null */
int stream_ready_to_play(StreamPort *port);
void set_stream_wait(StreamPort *port, int wait);
/* return 1 with all four outputs set once the stream reaches ADX_HEADER_READY.
 * *sample is the stream's place in its clip, and *left the samples after it.
 * before that it sets *status alone and returns 0, and a null port sets
 * nothing. the clip's length must not be 0: the original divides by it */
int get_stream_time(StreamPort *port, int *status, int *count, int *sample,
                    int *left);
/* copy get_stream_time's results into *state. with a time sample it also
 * reads the port's volume and pans. without one it zeroes sample and
 * remaining */
void read_stream_state(StreamPort *port, StreamState *state);
/* mark *state unread: status, has_time_sample and volume -1, and sample and
 * remaining 0. it leaves the pans as they were */
void reset_stream(StreamState *state);
/* stop the music, and have the driver start the playlist track names at its
 * next update. the sound task and the driver must exist. don't pass
 * MUSIC_STOP while a start is pending. MUSIC_STOP leaves music_pending as it
 * was, and the pending start then reads music_entries[-1] */
void select_music(int track);
/* select_localized_stream_track plays language_files[language][track] on
 * streams[STREAM_VOICE], and select_fixed_stream_track plays
 * stream_files[track]. either stops the other, and -1 stops whichever plays */
void select_localized_stream_track(int track);
void select_fixed_stream_track(int track);

/* each update polls both streams. it then starts a pending playlist, or else
 * steps the voice stream and the music queue. init_sound_driver's track is the
 * first playlist, or MUSIC_STOP for none */
void update_sound_driver(SoundDriver *driver);
void draw_sound_driver(Task *task);
void init_sound_driver(SoundDriver *driver, int track);
void destroy_sound_driver(SoundDriver *driver);

/* resolve_music_group sets driver->music_group from music_id. start_music
 * queues a MUSIC_LOOP playlist whole, so it must end in a null link.
 * next_music_clip reads only next[0] */
void resolve_music_group(SoundDriver *driver);
void start_music(SoundDriver *driver);
void update_music_queue(SoundDriver *driver);
MusicClip *next_music_clip(SoundDriver *driver);

/* update_sound_driver runs the one driver->mode names. each starts its track
 * and pauses it while the queue is paused or disabled. once the track ends it
 * sets STREAM_OFF */
void update_localized_stream(SoundDriver *driver);
void update_fixed_stream(SoundDriver *driver);

/* poll_streams reads both streams' state and the queue's flags.
 * apply_stream_levels sets fixed volumes for the title, garage, results, demos
 * and ending: music -50 and voices 0. other groups take the preset's volumes */
void poll_streams(SoundDriver *driver);
void advance_stream_timer(SoundDriver *driver);
void adjust_stream_timer(SoundDriver *driver);
void apply_stream_levels(SoundDriver *driver);

/* 1 while the stream is stopped or ended or ADXT_IsIbufSafety finds its input
 * safe, and 0 otherwise */
int stream_buffer_safe(StreamPort *port);

/* 0 while the music's buffer isn't safe, unless the playlist ignores it, and 1
 * otherwise. without the driver it returns 1 */
int stream_allows_read(void);

#endif
