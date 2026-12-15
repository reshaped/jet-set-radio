#include "player/player.h"
#include "graffiti/graffiti_strokes.h"
#include "graffiti/graffiti_score.h"
#include "player/player_movement.h"
#include "player/player_sound.h"
#include "motion/angles.h"
#include "player/player_graffiti.h"

/* a flick takes the stick past FLICK_LENGTH */
#define FLICK_LENGTH 0.8F

/* the points a stroke earns when the stick goes from rest straight into its
 * first gesture's sector */
enum { CLEAN_START_BONUS = 50 };

static inline GraffitiSequence *sequence_for(Player *player)
{
    unsigned type = player->graffiti_type;
    unsigned row = (type << 3) - type;
    GraffitiSequence *sequences =
        (GraffitiSequence *)((char *)&graffiti_sequences +
                             row * sizeof(GraffitiSequence));
    return &sequences[player->graffiti_sequence];
}

static inline int advance_gesture(Player *player, GraffitiSequence *sequence)
{
    ++player->gesture_index;
    player->gesture_state = GESTURE_FIND_START;
    voice_graffiti_gesture(player, sequence);
    return player->gesture_index >= sequence->count;
}

#pragma opt_common_subs off
#pragma opt_propagation off
int read_graffiti_gesture(Player *player)
{
    unsigned type, step, index;
    int angle;
    int failed;
    GraffitiGesture *gesture;
    GraffitiSequence *sequence;
    float length;

    type = player->graffiti_type;
    step = player->graffiti_sequence;
    sequence =
        (GraffitiSequence *)((char *)&graffiti_sequences +
                             ((type << 3) - type) * sizeof(GraffitiSequence));
    sequence += step;
    index = sequence->gesture[player->gesture_index];
    gesture = (GraffitiGesture *)((char *)graffiti_gestures +
                                  ((index << 3) - index) * sizeof(int));
    failed = 0;
    angle = player_stick_angle(player->task.parent);
    length = player_stick_length(player->task.parent);

    switch (gesture->direction) {
    case INCREASING:
        if (angle_delta(player->gesture_angle, angle) < 0) {
            failed = 1;
        }
        break;
    case DECREASING:
        if (angle_delta(player->gesture_angle, angle) > 0) {
            failed = 1;
        }
        break;
    }
    if (length <= STICK_AT_REST) {
        failed = 1;
    }

    switch (player->gesture_state) {
    case GESTURE_FIND_START:
        if (angle_delta(gesture->low, angle) > 0 &&
            angle_delta(gesture->high, angle) < 0 && length > STICK_AT_REST &&
            player->gesture_length <= STICK_AT_REST &&
            player->gesture_index == 0) {
            player->graffiti_bonus = CLEAN_START_BONUS;
        }
        if (gesture->direction == FLICK) {
            /* De La, the Japanese release, tests the flick's direction on
             * the tick its length passes FLICK_LENGTH. the US and European
             * releases test the tick before */
#ifdef JGR_JP
#define FLICK_ANGLE angle
#else
#define FLICK_ANGLE player->gesture_angle
#endif
            if (length > FLICK_LENGTH &&
                player->gesture_length <= FLICK_LENGTH &&
                angle_delta(gesture->low, FLICK_ANGLE) > 0 &&
                angle_delta(gesture->high, FLICK_ANGLE) < 0) {
                choose_gesture_motion(player);
                if (advance_gesture(player, sequence)) {
                    return GESTURE_COMPLETE;
                }
            }
#undef FLICK_ANGLE
            break;
        }
        if (angle_delta(gesture->low, player->gesture_angle) > 0 &&
            angle_delta(gesture->high, player->gesture_angle) < 0 &&
            length > STICK_AT_REST) {
            switch (gesture->direction) {
            case INCREASING:
                if (angle_delta(gesture->start, player->gesture_angle) <= 0 &&
                    angle_delta(gesture->start, angle) >= 0) {
                    choose_gesture_motion(player);
                    player->gesture_state = GESTURE_TRACE_ARC;
                } else {
                    return GESTURE_WAIT;
                }
                break;
            case DECREASING:
                if (angle_delta(gesture->start, player->gesture_angle) >= 0 &&
                    angle_delta(gesture->start, angle) <= 0) {
                    choose_gesture_motion(player);
                    player->gesture_state = GESTURE_TRACE_ARC;
                } else {
                    return GESTURE_WAIT;
                }
                break;
            default:
                for (;;) {
                }
            }
        } else {
            return GESTURE_WAIT;
        }
        /* fall through: the stick can cross the arc's end on the tick it
         * crosses the start */
    case GESTURE_TRACE_ARC:
        if (failed) {
            return GESTURE_MISSED;
        }
        switch (gesture->direction) {
        case INCREASING:
            if (angle_delta(gesture->end, player->gesture_angle) <= 0 &&
                angle_delta(gesture->end, angle) >= 0) {
                if (advance_gesture(player, sequence)) {
                    return GESTURE_COMPLETE;
                }
            }
            break;
        case DECREASING:
            if (angle_delta(gesture->end, player->gesture_angle) >= 0 &&
                angle_delta(gesture->end, angle) <= 0) {
                if (advance_gesture(player, sequence)) {
                    return GESTURE_COMPLETE;
                }
            }
            break;
        }
        break;
    }
    return GESTURE_ACTIVE;
}

#pragma opt_strength_reduction off
#pragma opt_common_subs on
#pragma opt_propagation on
void choose_gesture_motion(Player *player)
{
    unsigned i, count, offset, mask;
    int choices[32];

    count = 0;
    offset = count;
    mask = graffiti_motion_masks[sequence_for(player)
                                     ->gesture[player->gesture_index]];

    for (i = 0; i < 32; ++i) {
        if ((1U << i) & mask) {
            *(int *)((char *)choices + offset) = i;
            ++count;
            offset += sizeof(int);
        }
    }
    player->motion =
        player_graffiti_motions[player->effect_camera]
                               [choices[player_random(player, count)]];
}

#pragma opt_strength_reduction on
#pragma opt_common_subs off
#pragma opt_propagation off
void advance_graffiti_paint(Player *player)
{
    GraffitiSequence *sequence = sequence_for(player);
    float *paint;
    float painted;
    unsigned progress;
    TargetState *target;

    paint = &player->stroke_progress;
    *paint += player->inverse_motion_frames *
              (unsigned)(STROKE_COMPLETE / sequence->count);

    progress = (unsigned)(painted = player->stroke_progress);
    target = player->target;
    if (target->progress < (unsigned)painted) {
        target->progress = progress;
    }
}

#pragma opt_common_subs on
#pragma opt_propagation on
void choose_spray_idle(Player *player)
{
    player->motion = graffiti_motion_choices[player_random(player, 4)];
}

void choose_spray_start(Player *player)
{
    player->motion = graffiti_motion_choices_alt[player_random(player, 4)];
}

void choose_spray_miss(Player *player)
{
    if (player_random(player, 2)) {
        player->motion = ACTION_SPRAY_MISS_A;
    } else {
        player->motion = ACTION_SPRAY_MISS_B;
    }
}

void miss_graffiti_stroke(Player *player)
{
    --player->spray_count;
    player->spray_state = SPRAY_WAIT_FOR_PROMPT;
    player_effect_10(player);
    choose_spray_miss(player);
    player->graffiti_sequence = 0;
    activate_graffiti_score(player);
    drop_graffiti_prompt(player);
    vibrate_graffiti_miss(player);
}

void complete_graffiti_stroke(Player *player)
{
    int stroke = player->target->stroke;
    --player->spray_count;
    player->target->flashing = 1;
    player->target->progress = 0;
    player->target->stroke = player->target->stroke + 1;
    ++player->stroke_index;
    player->spray_state = SPRAY_WAIT_FOR_PROMPT;
    if (player->stroke_index >= player->stroke_count) {
        if (!attract_playback && !(player->flags & PLAYER_SECONDARY) &&
            !(player->flags & PLAYER_HIDE_SCORE)) {
            create_gesture_effect(0, 60);
        }
        player_effect_12(player);
        player->training_final_stroke = 1;
    } else {
        play_indexed_player_effect(player, stroke);
    }
    score_graffiti_prompt(player);
    ++player->graffiti_sequence;
}

#pragma opt_common_subs off
static inline void close_target(Player *player)
{
    if (player->stroke_index >= player->stroke_count) {
        player->target->completed = 1;
        check_player_graffiti_trigger(player);
    }
    player->target->active = 0;
}

static inline void clear_graffiti_tasks(Player *player)
{
    int i;
    for (i = player->prompt_task; i <= player->last_point_task; ++i) {
        Task *task = find_task(i);
        if (task) {
            delete_task(task);
        }
    }
    activate_graffiti_score(player);
    player->target = 0;
}

void exit_graffiti(Player *player, int jump)
{
    close_target(player);
    if (jump) {
        set_player_air_state(player, TAKEOFF_GROUND_JUMP);
    } else {
        player_resume(player, RESUME_RESET_SKATE);
    }
    clear_graffiti_tasks(player);
}

void interrupt_graffiti(Player *player)
{
    close_target(player);
    clear_graffiti_tasks(player);
}

void resume_after_graffiti(Player *player)
{
    player_resume(player, RESUME_RESET_SKATE);
}

void voice_graffiti_gesture(Player *player, GraffitiSequence *sequence)
{
    if (player->gesture_index >= sequence->count &&
        player->stroke_index + 1 >= player->stroke_count) {
        play_player_voice_0_or_1(player);
    } else {
        play_player_voice_7_to_9(player);
    }
}
