#include "timing.h"
#include "event/script_player.h"
#include "event/script_actor.h"
#include "archives/buffers.h"
#include "draw/fade.h"
#include "camera/camera_parent.h"
#include "event/letterbox.h"
#include "task/factories.h"
#include "task/event.h"
#include "task/queue.h"
#include "task/scene.h"
#include "input/input.h"
#include "game.h"

/* CAM_EVENT_SELECT picks an event with the pad in port D. left and right
 * move the event ID by one, and up and down by EVENT_PAGE_STEP */
enum { EVENT_SELECTOR_PAD = 3, EVENT_PAGE_STEP = 5 };

/* the letterbox bars' full heights in pixels, as init_letterbox sets them */
enum { EVENT_TOP_BAR = 70, EVENT_BOTTOM_BAR = 90 };

/* the first EVENT_UNSKIPPABLE_TICKS ticks that skip_timer counts take no
 * skip */
enum { EVENT_UNSKIPPABLE_TICKS = 1 };

static FadeTask *event_fade;
#ifdef NONMATCHING
static CameraParent *camera_event_owner;
static unsigned camera_event_owned_mask;

void claim_camera_event_ownership(CameraParent *parent, unsigned mask)
{
    if (parent) {
        camera_event_owner = parent;
        camera_event_owned_mask |= mask;
    }
}

void release_camera_event_ownership(CameraParent *parent)
{
    if (parent && camera_event_owner == parent) {
        if (camera_event_owned_mask & CAM_OWN_EVENT) {
            set_current_event(EVENT_NONE);
        }
        if (camera_event_owned_mask & CAM_OWN_BUSY) {
            request_end_busy = 1;
        }
        camera_event_owner = 0;
        camera_event_owned_mask = 0;
    }
}
#endif

void update_camera_parent(Task *base)
{
    CameraParent *task = (CameraParent *)base;
    EventInfo info;
    Bar bar;
    FadeTask *fade;
    EventInfo finish, skip;
    if (!(task->start_flags & CAM_START_FORCED) && should_cancel_event()) {
#ifdef NONMATCHING
        release_camera_event_ownership(task);
        delete_task(base);
        return;
#else
        /* delete_task only marks the task. the original goes on to run
         * this tick's state */
        delete_task(base);
#endif
    }
    switch (task->state) {
    case CAM_EVENT_INIT:
        task->state = CAM_EVENT_SELECT;
        break;
    case CAM_EVENT_SELECT:
        if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_B) {
            delete_task(base);
        } else if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_A) {
            task->state = CAM_EVENT_LOAD_SCRIPT;
        } else if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_RIGHT) {
            ++task->event_id;
            if (task->event_id > EVENT_COUNT - 1) {
                task->event_id = 0;
            }
        } else if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_LEFT) {
            --task->event_id;
            if (task->event_id < 0) {
                task->event_id = EVENT_COUNT - 1;
            }
        } else if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_UP) {
            task->event_id += EVENT_PAGE_STEP;
            if (task->event_id > EVENT_COUNT - 1) {
                task->event_id = EVENT_COUNT - 1;
            }
        } else if (buttons[EVENT_SELECTOR_PAD].pressed & PAD_DOWN) {
            task->event_id -= EVENT_PAGE_STEP;
            if (task->event_id < 0) {
                task->event_id = 0;
            }
        }
        break;
    case CAM_EVENT_LOAD_SCRIPT:
        if (!find_task(TASK_TRANSITION)) {
            load_event_script(task, task->event_id);
#ifdef NONMATCHING
            if (!find_task(TASK_TRANSITION)) {
                delete_task(base);
                return;
            }
#endif
            task->state = CAM_EVENT_WAIT_SCRIPT;
        }
        break;
    case CAM_EVENT_WAIT_SCRIPT:
        if (!find_task(TASK_TRANSITION)) {
            task->state = CAM_EVENT_SETUP;
        }
        break;
    case CAM_EVENT_SETUP:
        reset_script_banks();
        hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
        get_letterbox_bar(&bar, LETTERBOX_TOP);
        bar.limit = EVENT_TOP_BAR;
        set_letterbox_bar(&bar, LETTERBOX_TOP);
        get_letterbox_bar(&bar, LETTERBOX_BOTTOM);
        bar.limit = EVENT_BOTTOM_BAR;
        set_letterbox_bar(&bar, LETTERBOX_BOTTOM);
        task->command = event_resources->entries[EVENT_SETUP];
        task->state = CAM_EVENT_RUN_SETUP;
        display_enabled = 1;
        break;
    case CAM_EVENT_FADE_IN:
        event_fade = (FadeTask *)create_fade_task_alt(base);
        begin_fade(event_fade, EVENT_FADE_COLOR,
                   -SCREEN_FADE_STEP * MOTION_STEP);
        task->state = CAM_EVENT_RUN_SETUP;
        break;
    case CAM_EVENT_WAIT_FADE_IN:
        if (!get_fade_state(event_fade)) {
            task->state = CAM_EVENT_RUN_SETUP;
        }
        break;
    case CAM_EVENT_RUN_SETUP:
        task->command = run_script(task->command);
        if (task->command->opcode == SCRIPT_WAIT) {
            wait_for_script(task, task->command);
        } else if (task->command->opcode == SCRIPT_END) {
            task->unused_time = 0;
            task->state = CAM_EVENT_WAIT_BANKS;
            task->command = event_resources->entries[EVENT_PLAYBACK];
        } else {
            for (;;) {
            }
        }
        break;
    case CAM_EVENT_WAIT_BANKS:
        if (poll_script_banks_before_textures()) {
            if (task->textures) {
                task->buffer = option_buffer;
                task->state = CAM_EVENT_LOAD_TEXTURES;
            } else {
                task->state = CAM_EVENT_READY;
            }
        }
        break;
    case CAM_EVENT_LOAD_TEXTURES:
        if (!find_task(TASK_TRANSITION)) {
            load_event_textures(task, task->event_id);
#ifdef NONMATCHING
            if (!find_task(TASK_TRANSITION)) {
                delete_task(base);
                return;
            }
#endif
            task->state = CAM_EVENT_WAIT_TEXTURES;
        }
        break;
    case CAM_EVENT_WAIT_TEXTURES:
        if (!find_task(TASK_TRANSITION)) {
            task->state = CAM_EVENT_READY;
        }
        break;
    case CAM_EVENT_READY:
        /* a preload holds here. a busy queue holds an event without
         * EVENT_HIDE_DISPLAY. a visible fade holds one with neither that
         * flag nor EVENT_ALLOW_FADE */
        if (lookup_event(task->event_id, &info)) {
            if (task->start_flags & CAM_START_PRELOAD) {
                break;
            }
            if (queue_busy && !(info.flags & EVENT_HIDE_DISPLAY)) {
                break;
            }
            fade = (FadeTask *)find_task(TASK_FADE);
            if (fade && (fade->visible & 0xff) &&
                !(info.flags & EVENT_HIDE_DISPLAY) &&
                !(info.flags & EVENT_ALLOW_FADE)) {
                break;
            }
        }
        /* fall through */
    case CAM_EVENT_BEGIN:
        if (poll_script_banks_before_play() && !request_disable) {
            task->elapsed = 0;
            set_current_event(task->event_id);
            request_busy = 1;
#ifdef NONMATCHING
            claim_camera_event_ownership(task, CAM_OWN_EVENT | CAM_OWN_BUSY);
#endif
            task->state = CAM_EVENT_PLAY;
        }
        break;
    case CAM_EVENT_DELAY:
        task->wait_frame += MOTION_STEP;
        if (task->wait_frame >= task->delay) {
            ++task->command;
            task->state = task->resume_state;
        }
        break;
    case CAM_EVENT_PLAY:
        task->command = run_script(task->command);
        if (task->command->opcode == SCRIPT_WAIT ||
            task->command->opcode == SCRIPT_WAIT_UNTIL) {
            wait_for_script(task, task->command);
        } else if (task->command->opcode == SCRIPT_END) {
            task->state = CAM_EVENT_CLEANUP;
            task->command = event_resources->entries[EVENT_CLEANUP];
        } else {
            for (;;) {
            }
        }
        break;
    case CAM_EVENT_CLEANUP:
        task->command = run_script(task->command);
        if (task->command->opcode == SCRIPT_WAIT) {
            wait_for_script(task, task->command);
        } else if (task->command->opcode == SCRIPT_END) {
            task->state = CAM_EVENT_FINISH;
            if (task->cleanup_flags & CAM_CLEANUP_PLAYER_POSE) {
                apply_script_player_pose();
            }
            if (task->cleanup_flags & CAM_CLEANUP_PLAYER_VIEW) {
                apply_camera_to_player_view();
            }
            set_current_event(EVENT_NONE);
            set_previous_event(task->event_id);
            request_end_busy = 1;
#ifdef NONMATCHING
            if (camera_event_owner == task) {
                camera_event_owner = 0;
                camera_event_owned_mask = 0;
            }
#endif
        } else {
            for (;;) {
            }
        }
        break;
    case CAM_EVENT_FADE_OUT:
        begin_fade(event_fade, EVENT_FADE_COLOR,
                   SCREEN_FADE_STEP * MOTION_STEP);
        task->state = CAM_EVENT_WAIT_FADE_OUT;
        break;
    case CAM_EVENT_WAIT_FADE_OUT:
        if (!get_fade_state(event_fade)) {
            task->state = CAM_EVENT_FINISH;
        }
        break;
    case CAM_EVENT_FINISH:
#ifdef JGR_JP
        if (lookup_event(task->event_id, &finish) &&
            !(finish.flags & EVENT_KEEP_LETTERBOX_JP)) {
#else
        if (lookup_event(task->event_id, &finish) &&
            !(finish.flags & EVENT_HIDE_DISPLAY)) {
#endif
            hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
        }
        delete_task(base);
#ifdef NONMATCHING
        return;
#else
        break;
#endif
    }

    switch (task->state) {
    case CAM_EVENT_DELAY:
#ifdef NONMATCHING
        /* @bug the original takes a skip during any delay. one in the setup
         * script jumps to cleanup before playback has begun. one in the
         * cleanup script starts that script again. the GCC port takes a skip
         * only where the delay resumes playback */
        if (task->resume_state != CAM_EVENT_PLAY) {
            break;
        }
#endif
    case CAM_EVENT_PLAY:
        ++task->skip_timer;
        if (task->skip_timer > EVENT_UNSKIPPABLE_TICKS &&
            (buttons[0].pressed & PAD_A) &&
            lookup_event(task->event_id, &skip) && fade_active() != 1 &&
            (skip.flags & EVENT_CAN_SKIP)) {
            task->state = CAM_EVENT_CLEANUP;
            task->command = event_resources->entries[EVENT_CLEANUP];
        }
        break;
    }
    task->elapsed += MOTION_STEP;
}
