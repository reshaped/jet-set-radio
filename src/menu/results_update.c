#include "player/skater.h"
#include "timing.h"
#include "event/letterbox.h"
#pragma opt_propagation off
#include "task/stage.h"
#include "system/byte.h"
#include "input/input.h"
#include "player/player.h"
#include "menu/results.h"
#include "system/member_offset.h"
#include "task/event.h"
#include "graffiti/graffiti.h"
#include "task/scene.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "sound/playback.h"
#include "hud/hud_meters.h"

enum {
    FULL_HEALTH_BONUS = 3000,
    POINTS_PER_CAN = 100,
    HEALTH_STEP = 60,
    TIME_STEP = 90,
    CAN_INTERVAL = 5,
    TALLY_HOLD = 160,
    RECORD_HOLD = 45,
    END_POSE_FRAME = 200
};

static FadeTask *result_fade;

/* results->alpha reaches 128 in about half a second at either tick rate */
#ifdef JGR_PAL50
#define RESULT_ALPHA_STEP 10
#else
#define RESULT_ALPHA_STEP 8
#endif

#if defined(JGR_EU) || defined(JGR_JP)
#define TALLY_EFFECT_TICK(frame)                                               \
    ((int)((frame) * (GAME_TICKS_PER_SECOND / 30.0F)))
#else
#define TALLY_EFFECT_TICK(frame) (frame)
#endif

static inline int result_flag(unsigned layout, int index)
{
#ifdef __MWERKS__
    unsigned off = layout << 3;
    off += layout;
    return *(signed char *)(off + (unsigned)&layout_flags[0][index]);
#else
    return layout_flags[layout][index];
#endif
}

static inline int times_30(int value)
{
    int count = (value << 4) - value;
    return count << 1;
}

#define HEALTH_FIELD(offset) (*(int *)((char *)player + (offset)))

void update_results_task(StageResults *results)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    HudTimer *timer;
    HealthMeter *meter;
    int character, graffiti, time;
    unsigned health_offset, max_health_offset;
    unsigned offset;
    unsigned char *alpha;

    switch (results->state) {
    case RESULT_START:
        if (stage_group() == STAGE_FINAL) {
            results->state = RESULT_LEAVE;
            request_scene(SCENE_ENDING);
        } else {
            show_menu_letterbox(results->bars, 0.5F);
            results->state = RESULT_OPEN;
        }
        break;
    case RESULT_OPEN:
        results->state = RESULT_FADE_IN;
        break;
    case RESULT_FADE_IN:
        /* as in the image, alpha is stored at its offset in results but
         * loaded through a pointer */
        offset = MEMBER_OFFSET(StageResults, alpha);
        alpha = &results->alpha;
        *(unsigned char *)((char *)results + offset) =
            load_u8(alpha) + RESULT_ALPHA_STEP;
        results->color = (*alpha & 255U) << 24;
        if ((*alpha & 255U) >= 128 - RESULT_ALPHA_STEP) {
            results->alpha = 128;
            results->color = 0x80000000;
            results->state = RESULT_COUNT_TIME;
        }
        break;
    case RESULT_COUNT_TIME:
        if (result_flag(results->layout, RESULT_TIMER)) {
            timer = (HudTimer *)find_task(TASK_HUD_TIMER);
            if (!timer) {
                if (results->layout == LAYOUT_CRUSH) {
                    create_hud_timer(&results->task, TIMER_RESULTS_CENTER);
                } else {
                    create_hud_timer(&results->task, TIMER_RESULTS_RIGHT);
                }
                break;
            }
            if (results->layout == LAYOUT_CRUSH) {
#ifdef JGR_PAL50
                results->time_bonus =
                    stage_time_limit() * GAME_TICKS_PER_SECOND - timer->ticks;
#else
                results->time_bonus =
                    times_30(stage_time_limit()) - timer->ticks;
#endif
                results->total = results->time_bonus;
                results->state = RESULT_SHOW_TIME;
                timer->ticks = results->total;
                rank_stage_time(results, player);
                record_stage_time(results, player);
                if (!results->place) {
                    results->new_record = 1;
                }
                break;
            }
            /* 30 points per whole second left, at either tick rate */
            results->time_bonus =
                times_30(timer->ticks / GAME_TICKS_PER_SECOND);
            results->total += results->time_bonus;
            results->state = RESULT_COUNT_HEALTH;
        } else {
            results->state = RESULT_COUNT_HEALTH;
        }
        break;
    case RESULT_COUNT_HEALTH:
        if (result_flag(results->layout, RESULT_HEALTH)) {
            if (!find_task(TASK_HEALTH_METER)) {
                create_health_meter(&results->task, 1);
                break;
            }
            health_offset = MEMBER_OFFSET(Player, health);
            max_health_offset = MEMBER_OFFSET(Player, max_health);
            results->health_bonus =
                times_30((int)((float)HEALTH_FIELD(health_offset) /
                               HEALTH_FIELD(max_health_offset) * 100.0F));
            if (HEALTH_FIELD(health_offset) ==
                HEALTH_FIELD(max_health_offset)) {
                results->health_bonus += FULL_HEALTH_BONUS;
            }
            results->total += results->health_bonus;
            results->state = RESULT_COUNT_CANS;
        } else {
            results->state = RESULT_COUNT_CANS;
        }
        break;
    case RESULT_COUNT_CANS:
        if (result_flag(results->layout, RESULT_CANS)) {
            if (!find_task(TASK_GRAFFITI_METER)) {
                create_graffiti_meter(&results->task, 1);
                break;
            }
            {
                int count = player->spray_count;
                results->graffiti_bonus = count * POINTS_PER_CAN;
                results->total += results->graffiti_bonus;
            }
            rank_stage_score(results, player);
            record_stage_score(results, player);
            results->state = RESULT_TALLY;
            if (results->layout >= LAYOUT_GRAFFITI &&
                results->layout <= LAYOUT_CRUSH && !results->place) {
                results->new_record = 1;
            }
        } else {
            rank_stage_score(results, player);
            record_stage_score(results, player);
            results->state = RESULT_TALLY;
            if (results->layout >= LAYOUT_GRAFFITI &&
                results->layout <= LAYOUT_CRUSH && !results->place) {
                results->new_record = 1;
            }
        }
        break;
    case RESULT_TALLY:
        if ((buttons[0].pressed & PAD_A) ||
            (results->timer > TALLY_HOLD && results->tally_done)) {
            results->displayed = results->total;
            timer = (HudTimer *)find_task(TASK_HUD_TIMER);
            if (timer) {
                timer->ticks = 0;
            }
            if (player) {
                player->health = 0;
                player->spray_count = 0;
            }
            meter = (HealthMeter *)find_task(TASK_HEALTH_METER);
            if (meter) {
                meter->health = 0;
                meter->displayed = 0;
            }
            results->timer = 0;
            results->state = RESULT_HOLD;
            results->motion_frame = END_POSE_FRAME;
            break;
        }
        if (player &&
            results->timer ==
                TALLY_EFFECT_TICK(tally_voice_frames[player->character])) {
            play_effect(9, 0, 0, 6, 11, -1);
        }

        results->tally_done = 1;
        if (results->health_bonus > 0 &&
            result_flag(results->layout, RESULT_HEALTH)) {
            if (results->health_bonus < HEALTH_STEP) {
                results->displayed += results->health_bonus;
                results->health_bonus = 0;
            } else {
                results->displayed += HEALTH_STEP;
                results->health_bonus -= HEALTH_STEP;
            }
            results->tally_done = 0;
        }
        if (player) {
            if (player->health > 0) {
                player->health = player->health - 1;
                results->tally_done = 0;
            } else {
                player->health = 0;
            }
        }
        if ((time = results->time_bonus) > 0 &&
            result_flag(results->layout, RESULT_TIMER)) {
            if (time < TIME_STEP) {
                results->displayed += time;
                results->time_bonus = 0;
            } else {
                results->time_bonus = time - TIME_STEP;
                results->displayed += TIME_STEP;
            }
        }
        timer = (HudTimer *)find_task(TASK_HUD_TIMER);
        if (timer) {
            if (timer->ticks > 5 * GAME_TICKS_PER_SECOND) {
                timer->ticks -= 5 * GAME_TICKS_PER_SECOND;
                results->tally_done = 0;
            } else {
                timer->ticks = 0;
            }
        }
        if ((graffiti = results->graffiti_bonus) > 0 &&
            !(results->ticks % CAN_INTERVAL) &&
            result_flag(results->layout, RESULT_CANS)) {
            if (graffiti < POINTS_PER_CAN) {
                results->displayed += results->graffiti_bonus;
                results->graffiti_bonus = 0;
            } else {
                results->graffiti_bonus =
                    results->graffiti_bonus - POINTS_PER_CAN;
                results->displayed += POINTS_PER_CAN;
            }
            if (player->spray_count > 0) {
                player->spray_count = player->spray_count - 1;
            } else {
                player->spray_count = 0;
            }
            results->tally_done = 0;
        }
        results->timer++;
        break;
    case RESULT_SHOW_TIME:
        if ((buttons[0].pressed & PAD_A) ||
            (results->timer > TALLY_HOLD && results->tally_done)) {
            results->timer = 0;
            results->state = RESULT_HOLD;
            results->motion_frame = END_POSE_FRAME;
            break;
        }
        if (player && results->timer == time_voice_ticks[player->character]) {
            play_effect(9, 0, 0, 6, 11, -1);
        }
        results->tally_done = 1;
        results->timer++;
        break;
    case RESULT_HOLD:
        if (results->timer > RECORD_HOLD) {
            result_fade = (FadeTask *)find_task(TASK_FADE);
            if (!result_fade) {
                result_fade = (FadeTask *)create_fade_task_alt(&results->task);
            }
            begin_fade(result_fade, 0xff000000, SCREEN_FADE_STEP * MOTION_STEP);
            results->state = RESULT_FADE_OUT;
        }
        results->timer++;
        break;
    case RESULT_FADE_OUT:
        if (get_fade_state(result_fade)) {
            break;
        }
        character = result_character();
        if (character > SKATER_BEAT) {
            start_forced_camera_event(result_camera_events[character]);
            results->state = RESULT_WAIT_EVENT;
            if (character == SKATER_GUM) {
                request_scene(SCENE_STAGE);
            } else if (character == SKATER_TAB) {
                request_scene(SCENE_DEMO);
            } else if (character == SKATER_CUBE) {
                Scene *scene = (Scene *)find_task(TASK_SCENE);
                request_scene(SCENE_STAGE);
                scene->selection.character = SKATER_COMBO;
            } else if (character == SKATER_COMBO) {
                request_scene(SCENE_DEMO);
            } else {
                request_scene(SCENE_SAVE_PROMPT);
            }
        } else {
            switch (get_play_state()) {
            case PLAY_JET_GRAFFITI:
            case PLAY_JET_TECHNIQUE:
            case PLAY_JET_CRUSH:
                if (results->new_record) {
                    request_scene(SCENE_SAVE_PROMPT);
                } else {
                    request_scene(SCENE_GARAGE);
                }
                results->state = RESULT_LEAVE;
                break;
            default:
                request_scene(SCENE_DEMO);
                results->state = RESULT_LEAVE;
                break;
            }
        }
        break;
    case RESULT_WAIT_EVENT:
        if (event_in_progress() != 1) {
            results->state = RESULT_LEAVE;
        }
        break;
    case RESULT_LEAVE:
        if (requested_scene() == SCENE_GARAGE ||
            requested_scene() == SCENE_ENDING) {
            delete_task(find_task(TASK_STAGE_RUN));
        } else {
            delete_task(find_task(TASK_PLAY));
        }
        break;
    }
    results->ticks++;
}
