#include "timing.h"
#include "task/create_call.h"
#include "event/attract.h"
#include "player/player.h"
#include "hud/hud_meters.h"
#include "hud/trick_display.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

/* the init callbacks read high from bits 16 up and low from bits 0 to 15.
 * low must fit in 16 bits */
#define TRICK_ARG(high, low)                                                   \
    ((void *)(unsigned long)(((unsigned)(high) << 16) | (low)))

/* a grind scores GRIND_WINDOW_MULTIPLIER while player->grind_trick_window
 * runs, and BASE_MULTIPLIER after it, as a wall ride does */
enum {
    BASE_MULTIPLIER = 1,
    AIR_MULTIPLIER = 3,
    DOUBLE_AIR_MULTIPLIER = 2 * AIR_MULTIPLIER,
    SPIN_MULTIPLIER = 3,
    TURN_MULTIPLIER = 2,
    GRIND_WINDOW_MULTIPLIER = 2
};

#ifdef NONMATCHING
static void init_trick_score_cb(Task *task, void *arg)
{
    init_trick_score((TrickScore *)task, (unsigned)(uintptr_t)arg);
}
static void update_trick_score_cb(Task *task)
{
    update_trick_score((TrickScore *)task);
}
static void draw_trick_score_cb(Task *task)
{
    draw_trick_score((TrickScore *)task);
}
static void finish_trick_score_cb(Task *task)
{
    finish_trick_score((TrickScore *)task);
}
static void init_trick_name_cb(Task *task, void *arg)
{
    init_trick_name((TrickName *)task, (unsigned)(uintptr_t)arg);
}
static void update_trick_name_cb(Task *task)
{
    update_trick_name((TrickName *)task);
}
static void draw_trick_name_cb(Task *task)
{
    draw_trick_name((TrickName *)task);
}
#endif

void award_trick(Player *player, int index, int kind)
{
    Task *parent;
    int found, points, i, multiplier, last, id;

    if (attract_playback || (player->flags & PLAYER_HIDE_SCORE)) {
        return;
    }

    parent = find_task(TASK_HUD_ROOT);
    if (player->combo >= TRICK_POINTS_COUNT) {
        points = trick_points[TRICK_POINTS_COUNT - 1];
    } else {
        points = trick_points[player->combo];
    }

    switch (kind) {
    case TRICK_AIR:
        multiplier = AIR_MULTIPLIER;
        break;
    case TRICK_DOUBLE_AIR:
        multiplier = DOUBLE_AIR_MULTIPLIER;
        break;
    case TRICK_SPIN:
        multiplier = SPIN_MULTIPLIER;
        break;
    case TRICK_TURN:
        multiplier = TURN_MULTIPLIER;
        break;
    case TRICK_GRIND:
    case TRICK_GRIND_ALT:
        if (player->grind_trick_window > 0) {
            multiplier = GRIND_WINDOW_MULTIPLIER;
        } else {
            multiplier = BASE_MULTIPLIER;
        }
        break;
    default:
        multiplier = BASE_MULTIPLIER;
        break;
    }

    /* the popup credits the trick's points as it ends, in
     * finish_trick_score. with every score ID taken, no popup starts and the
     * points go uncredited */
    id = find_free_task_id(TASK_TRICK_SCORE_FIRST, TASK_TRICK_SCORE_LAST);
    if (id >= 0 && parent) {
#ifdef NONMATCHING
        create_task_with_arg(parent, update_trick_score_cb, draw_trick_score_cb,
                             init_trick_score_cb, finish_trick_score_cb,
                             sizeof(TrickScore), id,
                             TRICK_ARG(multiplier, points), 0);
#else
        create_task_with_arg(
            parent, (TaskCallback)update_trick_score,
            (TaskCallback)draw_trick_score, (TaskInit)init_trick_score,
            (TaskCallback)finish_trick_score, sizeof(TrickScore), id,
            TRICK_ARG(multiplier, points), 0);
#endif
    }

    /* keep the first name showing this trick, with its hold started again, and
     * delete every other name. a deleted name keeps its ID until the traversal
     * unlinks it. a new name may then find every ID still taken. the trick then
     * shows no name */
    found = 0;
    i = TASK_TRICK_NAME_FIRST;
    last = TASK_TRICK_NAME_LAST;
    do {
        TrickName *name = (TrickName *)find_task(i);
        if (name) {
            if (name->index == index && name->kind == kind) {
                if (found) {
                    delete_task(&name->task);
                } else {
                    found = 1;
                    if (kind == TRICK_TURN) {
                        name->hold = TRICK_SHORT_HOLD_TICKS;
                    } else {
                        name->hold = TRICK_NAME_HOLD_TICKS;
                    }
                }
            } else {
                delete_task(&name->task);
            }
        }
    } while (++i <= last);
    if (!found) {
        id = find_free_task_id(TASK_TRICK_NAME_FIRST, TASK_TRICK_NAME_LAST);
        if (id >= 0 && parent) {
#ifdef NONMATCHING
            START_TASK_WITH_ARG(parent, update_trick_name_cb,
                                draw_trick_name_cb, init_trick_name_cb, 0,
                                sizeof(TrickName), id,
                                TRICK_ARG(kind, index & 0xffff), 0);
#else
            START_TASK_WITH_ARG(parent, (TaskCallback)update_trick_name,
                                (TaskCallback)draw_trick_name,
                                (TaskInit)init_trick_name, 0, sizeof(TrickName),
                                id, TRICK_ARG(kind, index & 0xffff), 0);
#endif
        }
    }

    player->combo_distance = 0.0F;
    if (kind != TRICK_TURN) {
        ++player->combo;
    }
}
