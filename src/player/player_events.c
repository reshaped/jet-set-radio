#include "timing.h"
#include "player/player_sound.h"
#include "menu/training.h"
#include "object/route_marker.h"
#include "player/player.h"

/* ticks until update_player_events dismisses the route marker. nothing sets
 * it above zero */
int event_timer;

/* what current_training_objective returns: an index into the stage's list of
 * objectives */
enum TrainingLesson {
    LESSON_SKATE_STRAIGHT = 0,
    LESSON_KEEP_SKATING = 1,
    LESSON_BOOST = 2,
    LESSON_BRAKE = 3,
    LESSON_RECENTER = 4,
    LESSON_JUMP = 5,
    LESSON_FAST_JUMP = 6,
    LESSON_LAND_HIGHER = 7,
    LESSON_GRIND = 8,
    LESSON_FAST_GRIND = 9,
    LESSON_GRIND_JUMP = 10,
    LESSON_GRIND_TRICK = 11,
    LESSON_COMBO_10 = 12,
    LESSON_WALL_RIDE = 13,
    LESSON_SURFACE_JUMP = 14,
    LESSON_COMBO_20 = 15,
    LESSON_PICKUP = 16,
    LESSON_GROUP_SPRAY = 17,
    LESSON_FINAL_STROKE = 18,
    LESSON_COMBO_30 = 19,
    LESSON_QUICK_TURN = 20,
    LESSON_AIR_SPIN = 21,
    LESSON_COMBO_50 = 22
};

/* LESSON_SKATE_STRAIGHT takes more than SKATE_STRAIGHT_DISTANCE decimetres
 * skated without a break. LESSON_KEEP_SKATING takes more than
 * KEEP_SKATING_SECONDS */
#define SKATE_STRAIGHT_DISTANCE 100
#define KEEP_SKATING_SECONDS 20
/* the training message a completed lesson shows */
#define COMPLETION_MESSAGE 24

int active_lesson(void);
void complete_lesson(Player *player);

void clear_player_events(Player *player)
{
    player->training_move = TRAINING_NONE;
    player->training_recenter = 0;
    player->training_pickup = 0;
    player->training_group_spray = 0;
    player->training_final_stroke = 0;
}

void update_player_events(Player *player)
{
    switch (active_lesson()) {
    case LESSON_SKATE_STRAIGHT:
        if (player->training_move == TRAINING_SKATE_STRAIGHT ||
            player->training_move == TRAINING_BOOST) {
            player->event_distance += player->speed;
            if (player->event_distance > SKATE_STRAIGHT_DISTANCE) {
                player->event_distance = 0;
                complete_lesson(player);
            }
        } else {
            player->event_distance = 0;
        }
        break;
    case LESSON_KEEP_SKATING:
        if (player->training_move == TRAINING_SKATE ||
            player->training_move == TRAINING_SKATE_STRAIGHT ||
            player->training_move == TRAINING_BOOST) {
            player->event_time += 1.0F / GAME_TICKS_PER_SECOND;
            if (player->event_time > KEEP_SKATING_SECONDS) {
                player->event_time = 0;
                complete_lesson(player);
            }
        } else {
            player->event_time = 0;
        }
        break;
    case LESSON_BOOST:
        if (player->training_move == TRAINING_BOOST) {
            complete_lesson(player);
        }
        break;
    case LESSON_BRAKE:
        if (player->training_move == TRAINING_BRAKE) {
            complete_lesson(player);
        }
        break;
    case LESSON_RECENTER:
        if (player->training_recenter) {
            complete_lesson(player);
        }
        break;
    case LESSON_JUMP:
        if (player->training_move == TRAINING_JUMP ||
            player->training_move == TRAINING_FAST_JUMP) {
            complete_lesson(player);
        }
        break;
    case LESSON_FAST_JUMP:
        if (player->training_move == TRAINING_FAST_JUMP) {
            complete_lesson(player);
        }
        break;
    case LESSON_LAND_HIGHER:
        if (player->training_move == TRAINING_LAND_HIGHER) {
            complete_lesson(player);
        }
        break;
    case LESSON_GRIND:
        if (player->training_move == TRAINING_GRIND ||
            player->training_move == TRAINING_FAST_GRIND) {
            complete_lesson(player);
        }
        break;
    case LESSON_FAST_GRIND:
        if (player->training_move == TRAINING_FAST_GRIND) {
            complete_lesson(player);
        }
        break;
    case LESSON_GRIND_JUMP:
        if (player->training_move == TRAINING_GRIND_JUMP ||
            player->training_move == TRAINING_GRIND_TRICK) {
            complete_lesson(player);
        }
        break;
    case LESSON_GRIND_TRICK:
        if (player->training_move == TRAINING_GRIND_TRICK) {
            complete_lesson(player);
        }
        break;
    case LESSON_COMBO_10:
        if (player->combo >= 10) {
            complete_lesson(player);
        }
        break;
    case LESSON_WALL_RIDE:
        if (player->training_move == TRAINING_WALL_RIDE) {
            complete_lesson(player);
        }
        break;
    case LESSON_SURFACE_JUMP:
        if (player->training_move == TRAINING_SURFACE_JUMP) {
            complete_lesson(player);
        }
        break;
    case LESSON_COMBO_20:
        if (player->combo >= 20) {
            complete_lesson(player);
        }
        break;
    case LESSON_PICKUP:
        if (player->training_pickup) {
            complete_lesson(player);
        }
        break;
    case LESSON_GROUP_SPRAY:
        if (player->training_group_spray) {
            complete_lesson(player);
        }
        break;
    case LESSON_FINAL_STROKE:
        if (player->training_final_stroke) {
            complete_lesson(player);
        }
        break;
    case LESSON_COMBO_30:
        if (player->combo >= 30) {
            complete_lesson(player);
        }
        break;
    case LESSON_QUICK_TURN:
        if (player->training_move == TRAINING_QUICK_TURN) {
            complete_lesson(player);
        }
        break;
    case LESSON_AIR_SPIN:
        if (player->training_move == TRAINING_AIR_SPIN) {
            complete_lesson(player);
        }
        break;
    case LESSON_COMBO_50:
        if (player->combo >= 50) {
            complete_lesson(player);
        }
        break;
    default:
        player->event_distance = 0;
        player->event_time = 0;
        break;
    }
    if (event_timer > 0 && --event_timer == 0) {
        set_route_marker_mode(MARKER_DISMISS);
    }
}

int active_lesson(void)
{
    return current_training_objective();
}

void complete_lesson(Player *player)
{
    complete_training_objective();
    show_training_message(COMPLETION_MESSAGE);
    player_effect_13(player);
}
