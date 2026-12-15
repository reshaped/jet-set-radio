#include "timing.h"
#include "enemy/enemy_tracking.h"
#include "task/demo.h"
#include "object/stage_play.h"
#include "menu/pause_menu.h"
#include "object/mission_set.h"
#include "player/player_input.h"
#include "stages/stage_time.h"
#include "runtime.h"
#include "task/trail.h"
#include "event/attract.h"
#include "input/input.h"
#include "stages/group.h"
#include "task/stage.h"
#include "task/event.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "menu/retry_menu.h"
#include "graffiti/graffiti.h"
#include "vmu/lcd.h"
#include "event/letterbox.h"
#include "sound/playback.h"
#include "hud/hud_meters.h"
#include "camera/view_commands.h"
#include "stages/stage_events.h"
#include "task/attract_readiness.h"
#include "menu/results.h"
#include "system/timer.h"
#include "sound/music.h"
#ifdef NONMATCHING
#include "camera/camera_parent.h"
#endif

#define REPLAY_LETTERBOX_SECONDS 0.5F

PlayerSpawn *playback_spawn;
int stage_failure_pending, time_up_pending, timed_clear_pending,
    target_clear_pending, stage_clear_pending;

void update_hud_root(Task *task);

void setup_stage_player(Task *task)
{
    PlayTask *play = (PlayTask *)task;
    struct TriggerStep **events = mission_player_events();
    int *list = events ? stage_trigger_result_address() : 0;
    spawn_stage_player(task, play->selection->character, events, list);
}

void setup_playback_player(Task *task)
{
#ifdef NONMATCHING
    void **table = mission_event_data_table();
    if (!table || !table[0] || !*(PlayerSpawn **)table[0]) {
        return;
    }
    playback_spawn = *(PlayerSpawn **)table[0];
#else
    playback_spawn = *(PlayerSpawn **)mission_event_data_table()[0];
#endif
    start_player_playback(task, &playback_spawn,
                          stage_playback_complete_address());
}

void setup_slot_players(Task *task)
{
    spawn_player_slots(task);
}

void setup_play_state(Task *task)
{
    unsigned state = get_play_state();
    switch (state) {
    case PLAY_STORY:
    case PLAY_JET_GRAFFITI:
    case PLAY_JET_TECHNIQUE:
    case PLAY_GANG_CHASE:
    case PLAY_TRICK_TRIAL:
    case PLAY_RACE:
    case PLAY_UNUSED_7:
    case PLAY_JET_CRUSH:
        setup_stage_player(task);
        break;
    case PLAY_PREVIEW:
        setup_playback_player(task);
        break;
    case PLAY_SLOTS:
        setup_slot_players(task);
        break;
    }
}

int stage_clear_requested(void)
{
    return find_task(TASK_PAUSE_MENU) ? 0 : stage_clear_pending;
}

int target_clear_requested(void)
{
    return find_task(TASK_PAUSE_MENU) ? 0 : target_clear_pending;
}

int timed_clear_requested(void)
{
    return find_task(TASK_PAUSE_MENU) ? 0 : timed_clear_pending;
}

int time_up_requested(void)
{
    return find_task(TASK_PAUSE_MENU) ? 0 : time_up_pending;
}

int stage_failure_requested(void)
{
    return find_task(TASK_PAUSE_MENU) ? 0 : stage_failure_pending;
}

void clear_play_requests(void)
{
    stage_clear_pending = 0;
    target_clear_pending = 0;
    timed_clear_pending = 0;
    time_up_pending = 0;
    stage_failure_pending = 0;
}

void set_stage_clear_request(int value)
{
    stage_clear_pending = value;
}
void set_timed_clear_request(int value)
{
    timed_clear_pending = value;
}
void set_time_up_request(int value)
{
    time_up_pending = value;
}
void set_stage_failure_request(int value)
{
    stage_failure_pending = value;
}

void init_play_task(Task *task, void *arg)
{
    PlayTask *play = (PlayTask *)task;
    Task *parent;
    int id;

    attract_playback = 0;
    clear_play_requests();
    use_area_heap_buffers(0);
    play->selection = arg;
    setup_play_state(task);
    create_task(task, update_hud_root, 0, 0, 0, sizeof(RootTask), TASK_HUD_ROOT,
                0);
    create_task_with_arg(task, update_stage_group, draw_stage_group,
                         (TaskInit)init_stage_group, destroy_stage_group,
                         sizeof(StageGroupTask), TASK_STAGE,
                         (void *)play->selection->stage_group, TASK_WHEN_BUSY);
    parent = find_task(TASK_HUD_ROOT);
    create_graffiti_score(task);
    create_graffiti_meter(parent, 0);
    create_area_message(parent);
    set_lcd_animation(0, 6);
    stage_time_limit();
    start_stage_enemies();
    srand((unsigned short)syTmrGetCount());
    play->ticks = 0;
    pause_stage_timer();
    id = stage_intro_camera();
    cover_screen();
#ifdef NONMATCHING
    {
        CameraParent *intro = start_camera_event(id);
        if (intro) {
            play->has_intro = 1;
            pause_stage_timer();
            request_busy = 1;
            claim_camera_event_ownership(intro, CAM_OWN_BUSY);
        } else {
            play->has_intro = 0;
        }
    }
#else
    start_camera_event(id);
    if (id >= 0) {
        play->has_intro = 1;
        pause_stage_timer();
        request_busy = 1;
    } else {
        play->has_intro = 0;
    }
#endif
    play->step = PLAY_START;
    graffiti_count = 0;
}

void init_demo_play(Task *task, void *arg)
{
    PlayTask *play = (PlayTask *)task;

    attract_playback = 1;
    clear_play_requests();
    use_area_heap_buffers(1);
    play->selection = arg;
    spawn_attract_players(task);
    create_task(task, update_hud_root, 0, 0, 0, sizeof(RootTask), TASK_HUD_ROOT,
                0);
    create_task_with_arg(task, update_stage_group, draw_stage_group,
                         (TaskInit)init_stage_group, destroy_stage_group,
                         sizeof(StageGroupTask), TASK_STAGE,
                         (void *)play->selection->sequence, 0);
    start_stage_enemies();
    srand(0);
    play->has_intro = 0;
    play->step = PLAY_RUNNING;
}

void init_stage_preview(Task *task, void *arg)
{
    PlayTask *play = (PlayTask *)task;
    int id;

    attract_playback = 0;
    clear_play_requests();
    use_area_heap_buffers(0);
    play->selection = arg;
    setup_play_state(task);
    create_task(task, update_hud_root, 0, 0, 0, sizeof(RootTask), TASK_HUD_ROOT,
                0);
    create_task_with_arg(task, update_stage_group, draw_stage_group,
                         (TaskInit)init_stage_group, destroy_stage_group,
                         sizeof(StageGroupTask), TASK_STAGE,
                         (void *)play->selection->stage_group, TASK_WHEN_BUSY);
    pause_stage_timer();
    id = stage_intro_camera();
    cover_screen();
#ifdef NONMATCHING
    {
        CameraParent *intro = start_camera_event(id);
        if (intro) {
            play->has_intro = 1;
            request_busy = 1;
            claim_camera_event_ownership(intro, CAM_OWN_BUSY);
        } else {
            play->has_intro = 0;
        }
    }
#else
    start_camera_event(id);
    if (id >= 0) {
        play->has_intro = 1;
        request_busy = 1;
    } else {
        play->has_intro = 0;
    }
#endif
    play->step = PLAY_START;
}

void destroy_play_task(Task *task)
{
    if (find_task(TASK_LETTERBOX)) {
        hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
    }
    set_lcd_mode(0);
}

void update_play_task(Task *task)
{
    PlayTask *play = (PlayTask *)task;
    Task *parent;
    FadeTask *fade;
    int visible;
    Scene *scene;

    find_task(TASK_HUD_ROOT);
    switch (play->step) {
    case PLAY_START:
        play->step = PLAY_WAIT_QUEUE;
        break;
    case PLAY_WAIT_QUEUE:
        if (!queue_busy) {
            switch (get_play_state()) {
            case PLAY_JET_GRAFFITI:
            case PLAY_JET_TECHNIQUE:
            case PLAY_RACE:
            case PLAY_JET_CRUSH:
                hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
                play->ticks = 0;
                request_disable = 1;
                play->menu = create_pause_menu(task, 1);
                play->step = PLAY_WAIT_BRIEFING;
                break;
            default:
                play->step = PLAY_WAIT_BRIEFING;
                break;
            }
        }
        break;
    case PLAY_WAIT_BRIEFING:
        if (!find_task(TASK_PAUSE_MENU)) {
            if (!play->has_intro) {
                fade_screen(OPAQUE_BLACK, -(SCREEN_FADE_STEP * MOTION_STEP));
            }
            if (stage_flags() & STAGE_LETTERBOX) {
                show_letterbox(1.0F / GAME_TICKS_PER_SECOND);
                set_letterbox_depth(LETTERBOX_BOTH, -0.2F);
            } else {
                hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
            }
            parent = find_task(TASK_HUD_ROOT);
            create_health_meter(parent, 0);
            create_hud_timer(parent, TIMER_STAGE);
            play->step = PLAY_RUNNING;
        }
        break;
    case PLAY_RUNNING:
        fade = (FadeTask *)find_task(TASK_FADE);
        visible = fade ? (fade->visible & 0xff) : 0;
        ++play->ticks;
        if ((buttons[0].pressed & PAD_START) &&
            play->ticks > GAME_TICKS_PER_SECOND / 2 && !attract_playback &&
            !find_task(TASK_ATTRACT) && get_play_state() != PLAY_PREVIEW &&
            !visible) {
            play_effect(1, 0, 0, 0, 1, -1);
            play->ticks = 0;
            request_disable = 1;
            play->menu = create_pause_menu(task, 0);
            play->step = PLAY_PAUSE;
        }
        if ((buttons[0].pressed & PAD_A) &&
            (stage_flags() & STAGE_ALLOW_SKIP)) {
            play->step = PLAY_SKIP;
        }
        if (queue_busy) {
            pause_stage_timer();
        } else {
            resume_stage_timer();
        }
        if (!find_task(TASK_PLAYER_INPUT)) {
            if (get_play_state() == PLAY_PREVIEW) {
                cover_screen();
            }
            delete_task(task);
        }
        break;
    case PLAY_PAUSE:
        ++play->ticks;
        if ((buttons[0].pressed & PAD_START) &&
            play->ticks > GAME_TICKS_PER_SECOND / 2) {
            play_effect(1, 0, 0, 0, 3, -1);
            request_enable = 1;
            delete_task(play->menu);
#if defined(JGR_JP) || defined(JGR_EU)
            play->menu = 0;
#endif
            play->ticks = 0;
            play->step = PLAY_RUNNING;
        }
        break;
    case PLAY_STAGE_CLEAR:
    case PLAY_TIMED_CLEAR:
        select_results_music();
        create_results_task(task);
        play->step = PLAY_WAIT_RESULTS;
        break;
    case PLAY_WAIT_RESULTS:
        if (!find_task(TASK_RESULTS)) {
            delete_task(task);
        }
        break;
    case PLAY_TIME_UP:
    case PLAY_STAGE_FAILED:
        find_task(TASK_SCENE);
        select_retry_music();
        if (play->step == PLAY_TIME_UP) {
            create_retry_menu(task, RETRY_TIME_UP);
        } else {
            create_retry_menu(task, RETRY_STAGE_FAILED);
        }
        play->step = PLAY_WAIT_RETRY;
        break;
    case PLAY_EXIT:
        fade_screen(OPAQUE_BLACK, (SCREEN_FADE_STEP * MOTION_STEP));
        play->step = PLAY_WAIT_EXIT;
        /* fall through */
    case PLAY_WAIT_EXIT:
        if (!fade_active()) {
            scene = (Scene *)find_task(TASK_SCENE);
            if (stage_group() == STAGE_SHIBUYA &&
                scene->selection.stage_index == SHIBUYA_TUTORIAL) {
                request_scene(SCENE_TITLE_LOAD);
            } else {
                request_scene(SCENE_GARAGE);
            }
            delete_stage_task();
        }
        break;
    case PLAY_SKIP:
        fade_screen(OPAQUE_BLACK, (SCREEN_FADE_STEP * MOTION_STEP));
        play->step = PLAY_WAIT_SKIP;
        /* fall through */
    case PLAY_WAIT_SKIP:
        if (!fade_active()) {
            delete_task(task);
        }
        break;
    }
}

typedef struct {
    Task task;
    int frame;
    float elapsed;
    int reserved;
} ReplayTask;

void init_replay(Task *task);
void update_replay(Task *task);
void draw_replay(Task *task);
void destroy_replay(Task *task);

void start_replay(Task *parent, int camera)
{
    replay_camera = camera;
    request_pause = 1;
    create_task(parent, update_replay, draw_replay, init_replay, destroy_replay,
                sizeof(ReplayTask), TASK_REPLAY, TASK_WHEN_PAUSED);
}

void set_play_step(int step)
{
    PlayTask *play = (PlayTask *)find_task(TASK_PLAY);
    if (play) {
        play->step = step;
    }
}

void update_hud_root(Task *task)
{
    RootTask *timer = (RootTask *)task;
    ++timer->counter;
}

void init_replay(Task *task)
{
    ReplayTask *replay = (ReplayTask *)task;
    replay->frame = QUEUE_COUNT - 1;
    replay->elapsed = 0.0F;
    set_letterbox_color(OPAQUE_BLACK, LETTERBOX_BOTH);
    show_letterbox(REPLAY_LETTERBOX_SECONDS);
    request_trail_clear();
}

void update_replay(Task *task)
{
    ReplayTask *replay = (ReplayTask *)task;
    queue_frame = replay->frame;
    replay_elapsed = replay->elapsed;
    --replay->frame;
    ++replay->elapsed;
    if (replay->frame < 0) {
        delete_task(task);
        request_resume = 1;
    }
}

void draw_replay(Task *task)
{
}

void destroy_replay(Task *task)
{
    request_trail_clear();
    hide_letterbox(REPLAY_LETTERBOX_SECONDS);
}
