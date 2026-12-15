#include "timing.h"
#include "sound/ambient_sound.h"
#include "sound/music.h"
#include "sound/playback.h"
#pragma opt_common_subs off
#include "event/demo_sequence.h"
#include "sound/stream.h"
#include "draw/fade.h"
#include "event/letterbox.h"
#include "input/input.h"
#include "task/scene.h"
#include "task/transition.h"

float demo_last_stick_length;
int demo_skipped;

void update_demo_sequence(DemoSequence *demo)
{
    Demo final_info, info;
    int track;
    unsigned direction;

    switch (demo->state) {
    case DEMO_COVER:
        cover_screen();
        demo->state = DEMO_BIND;
        break;
    case DEMO_BIND:
        prepare_demo_captures(demo);
        bind_demo_textures(demo, demo->id);
        demo->state = DEMO_CHECK_TRACK;
        break;
    case DEMO_WAIT_TRANSITION:
        if (!find_task(TASK_TRANSITION)) {
            demo->state = DEMO_CHECK_TRACK;
        }
        break;
    case DEMO_CHECK_TRACK:
        if (demo_track(demo->id, demo->group) >= 0) {
            demo->state = DEMO_LOAD_TRACK;
        } else {
            demo->state = DEMO_START_PLAYER;
        }
        break;
    case DEMO_LOAD_TRACK:
        load_demo_track(demo_track(demo->id, demo->group));
        demo->state = DEMO_WAIT_TRACK;
        break;
    case DEMO_WAIT_TRACK:
        if (demo_track_ready()) {
            demo->state = DEMO_START_TRACK;
        }
        break;
    case DEMO_START_TRACK:
        start_demo_track();
        demo->state = DEMO_START_PLAYER;
        break;
    case DEMO_START_PLAYER:
        if (!demo->data->groups) {
            for (;;) {
            }
        }
        show_letterbox(1.0F / GAME_TICKS_PER_SECOND);
        set_letterbox_depth(LETTERBOX_BOTH, -0.2F);
        create_demo_player();
        set_demo_groups(demo->data->groups);
        set_demo_group(demo->group);
        fade_screen(0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        demo->timer = 0;
        select_previous_demo_music();
        demo->state = DEMO_PLAY_GROUP;
        break;
    case DEMO_PLAY_GROUP:
        /* the demo player counts 30 Hz frames, so GAME_TICKS_PER_SECOND of
         * them make a second. in PAL50 they make five sixths of one. that far
         * before a group's end, the sequence loads the next group's track. a
         * next group with no track starts right then. the last group fades
         * out that far before its end */
        if (demo->data->groups[demo->group + 1]) {
            if (!demo->loading) {
                if (demo_group_ending(GAME_TICKS_PER_SECOND)) {
                    track = demo_track(demo->id, demo->group + 1);
                    if (track >= 0) {
                        load_demo_track(track);
                        demo->loading = 1;
                    } else {
                        ++demo->group;
                        set_demo_group(demo->group);
                        demo->timer = 0;
                        demo->loading = 0;
                    }
                }
            } else if (demo_track_ready()) {
                ++demo->group;
                set_demo_group(demo->group);
                demo->timer = 0;
                demo->loading = 0;
                start_demo_track();
            }
        } else {
            if (demo_frames_left() <= GAME_TICKS_PER_SECOND && !demo->ending) {
                fade_out_demo();
                demo->ending = 1;
            }
            if (demo_player_state() == DEMO_PLAYER_DONE) {
                demo->state = DEMO_WAIT_FADE;
            }
        }
        update_timeline(demo->data->timeline, demo->group, demo->timer);
        demo->timer += MOTION_STEP;
        if ((buttons[0].pressed & PAD_START) && fade_active() != 1) {
            /* @bug the original reads info's flags even for an invalid ID,
             * which leaves info unset */
#ifdef NONMATCHING
            if (lookup_demo(demo->id, &info) && (info.flags & DEMO_CAN_SKIP)) {
#else
            lookup_demo(demo->id, &info);
            if (info.flags & DEMO_CAN_SKIP) {
#endif
                demo_skipped = 1;
                fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
                select_fixed_stream_track(-1);
                demo->state = DEMO_WAIT_FADE;
            }
        }
        break;
    case DEMO_WAIT_FADE:
        demo->timer += MOTION_STEP;
        if (!fade_active()) {
            demo->ending = 0;
            demo->state = DEMO_FINISH;
        }
        break;
    case DEMO_SAVE_PROMPT:
        direction = stick_direction(0);
        if (buttons[0].pressed & PAD_A) {
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            if (demo->selected) {
                request_scene(SCENE_SAVE);
            } else {
                request_scene(SCENE_GARAGE);
            }
            demo->state = DEMO_FINISH;
        } else if ((buttons[0].pressed & PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            demo->selected = !demo->selected;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (demo_last_stick_length + PROMPT_STICK_PUSH <
                       sticks[0].length &&
                   ((direction & STICK_DIR_POS_X) ||
                    (direction & STICK_DIR_NEG_X))) {
            demo->selected = !demo->selected;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        demo_last_stick_length = sticks[0].length;
        break;
    case DEMO_FINISH: {
        release_demo_textures(demo->mask);
        hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
        if (lookup_demo(demo->id, &final_info) && final_info.next == -1) {
            clear_fade();
        }
        select_previous_demo_music();
        delete_task(&demo->task);
        break;
    }
    }
}
