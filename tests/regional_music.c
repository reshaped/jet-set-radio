#include <assert.h>
#include "sound/stream.h"
#include "task/demo.h"
#include "task/scene.h"
#include "task/stage.h"

void select_practice_title_music(void);
void choose_stage_music(void);
void select_results_music(void);
void select_previous_demo_music(void);

#if defined(JGR_EU) || defined(JGR_JP)
#define SONGS 21
#define EXTRA_RESULT 169
#define TITLE 175
#define DEMO 197
#else
#define SONGS 18
#define EXTRA_RESULT 166
#define TITLE 169
#define DEMO 188
#endif
/* playlist slots from EXTRA_SLOT on play the extra trial and result tracks,
 * from EXTRA_TRIAL_FIRST and EXTRA_RESULT. the slots below it play from
 * TRIAL_FIRST and RESULT_FIRST */
#define EXTRA_SLOT 15
#define TRIAL_FIRST 32
#define RESULT_FIRST 77
#define EXTRA_TRIAL_FIRST 163

static Scene scene;
static SoundTask sound;
static SoundDriver driver;

Task *find_task(int id)
{
    switch (id) {
    case SOUND_TASK:
        return &sound.task;
    case SOUND_DRIVER_TASK:
        return &driver.task;
    default:
        assert(id == TASK_SCENE);
        return &scene.task;
    }
}

int queued_demo(void)
{
    return 31;
}

int stage_primary_id(void)
{
    return 0;
}

void reset_effect_ports(void)
{
}

int stop_stream_port(StreamPort *port)
{
    (void)port;
    return 0;
}

void reset_stream(StreamState *state)
{
    *state = (StreamState){0};
}

int pause_stream(StreamPort *port, unsigned paused)
{
    (void)port;
    (void)paused;
    return 0;
}

void set_stream_wait(StreamPort *port, int wait)
{
    (void)port;
    (void)wait;
}

static void check_track(int track, int group)
{
    assert(sound.music_id == track && sound.music_group == group);
    assert(driver.music_id == track && driver.music_group == group);
}

static int result_track(int slot)
{
    return slot < EXTRA_SLOT ? RESULT_FIRST + slot
                             : EXTRA_RESULT + slot - EXTRA_SLOT;
}

int main(void)
{
    int slot;
    assert(MUSIC_ENTRY_COUNT == DEMO + 2);
    select_practice_title_music();
    check_track(TITLE, 4);
    for (slot = 0; slot < SONGS; ++slot) {
        /* Shibuya's tutorial plays practice track 14 for slot 15 as well as
         * for slot 14 */
        int practice = slot == EXTRA_SLOT ? 14 : slot;
        driver.ticks = slot;
        scene.selection.stage_index = SHIBUYA_TUTORIAL;
        choose_stage_music();
        check_track(TITLE + 1 + practice, 4);
        select_results_music();
        check_track(result_track(practice), 15);

        /* Shibuya's stage index 7, stage_map.h's TOKYO_JET_GRAFFITI, plays
         * the trial playlist */
        scene.selection.stage_index = 7;
        choose_stage_music();
        check_track(slot < EXTRA_SLOT ? TRIAL_FIRST + slot
                                      : EXTRA_TRIAL_FIRST + slot - EXTRA_SLOT,
                    4);
        select_results_music();
        check_track(result_track(slot), 15);
    }
    driver.ticks = SONGS;
    choose_stage_music();
    check_track(TRIAL_FIRST, 4);
    /* MUSIC_BANTAM_A ends with MUSIC_STAGE_RESULT */
    select_music(MUSIC_BANTAM_A);
    select_results_music();
    check_track(DEMO + 1, 14);
    select_previous_demo_music();
    check_track(DEMO, 26);
    return 0;
}
