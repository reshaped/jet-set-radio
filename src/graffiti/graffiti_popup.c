#include "event/attract.h"
#include "graffiti/graffiti_score.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

/* a popup's gravity is the height from its start to the next score row,
 * over POPUP_GRAVITY_DIVISOR. its vertical speed starts at POPUP_RISE times
 * its gravity. a direct popup starts at DIRECT_START_X and DIRECT_START_Y,
 * and aims for SCORE_TOP */
#define POPUP_GRAVITY_DIVISOR 84
#define POPUP_RISE (-14)
#define DIRECT_START_X 320
#define DIRECT_START_Y 360
#define POPUP_Z (-0.7F)

#pragma opt_propagation off
void init_graffiti_popup(GraffitiPopup *popup, void *arg)
{
    GraffitiScore *score;
    GraffitiPoints *points;
    float x;
    int width, height;

    points = arg;
    score = (GraffitiScore *)find_task(TASK_GRAFFITI_SCORE);
    popup->direct = 0;
    popup->score = *points;
    measure_digits(points->points, 1.0F, DIGITS_POINTS, &width, &height);
    x = points->position.x + width * 0.5F;
    if (score) {
        popup->gravity =
            (points->position.y - score->y) / POPUP_GRAVITY_DIVISOR;
    } else {
        popup->gravity = 0;
    }
    popup->x = x;
    popup->y = points->position.y;
    popup->vx = (SCORE_RIGHT - x) / SCORE_FLIGHT_TICKS;
    popup->vy = popup->gravity * POPUP_RISE;
    popup->timer = SCORE_FLIGHT_TICKS;
    if (score && points->total) {
        score->y += SCORE_ROW_HEIGHT;
    }
}

void init_direct_popup(GraffitiPopup *popup, void *arg)
{
    GraffitiPoints *points = arg;
    int width, height;
    float x;

    popup->direct = 1;
    popup->score = *points;
    measure_digits(points->points, 1.0F, DIGITS_POINTS, &width, &height);
    x = DIRECT_START_X + width * 0.5F;
    /* 360.0F is DIRECT_START_Y, spelled as a float */
    popup->gravity = (360.0F - SCORE_TOP) / POPUP_GRAVITY_DIVISOR;
    popup->x = x;
    popup->y = DIRECT_START_Y;
    popup->vx = (SCORE_RIGHT - x) / SCORE_FLIGHT_TICKS;
    popup->vy = popup->gravity * POPUP_RISE;
    popup->timer = SCORE_FLIGHT_TICKS;
}

#pragma opt_propagation reset

void update_graffiti_popup(GraffitiPopup *popup)
{
    Player *player = (Player *)popup->task.parent;

    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(&popup->task);
        return;
    }
    --popup->timer;
    if (popup->timer <= 0) {
        delete_task(&popup->task);
    }
    popup->x += popup->vx;
    popup->y += popup->vy;
    popup->vy += popup->gravity;
}

void draw_graffiti_popup(GraffitiPopup *popup)
{
    if (!queue_disabled && show_graffiti_hud((Player *)popup->task.parent)) {
#ifdef NONMATCHING
        wide_anchor = WIDE_LEFT;
#endif
        draw_aligned_digits(popup->x, popup->y, POPUP_Z, popup->score.points, 1,
                            DIGITS_POINTS);
#ifdef NONMATCHING
        wide_anchor = WIDE_MIDDLE;
#endif
    }
}

#ifdef NONMATCHING
void record_graffiti_points(int total, int bonus)
{
    GraffitiScore *score;
    if (!total && !bonus) {
        return;
    }
    score = (GraffitiScore *)find_task(TASK_GRAFFITI_SCORE);
    if (!score) {
        add_trick_points(total + bonus);
        return;
    }
    if (score->count + score->pending < SCORE_ROWS) {
        int slot = score->count + score->pending;
        score->points[slot] = total;
        score->bonus[slot] = bonus;
        score->pending++;
    } else if (score->pending > 0) {
        int last = score->count + score->pending - 1;
        score->points[last] += total;
        score->bonus[last] += bonus;
    } else if (score->count > 0) {
        score->points[score->count - 1] += total + bonus;
    } else {
        add_trick_points(total + bonus);
    }
}
#endif

void finish_graffiti_popup(GraffitiPopup *popup)
{
    if (popup->score.total) {
#ifdef NONMATCHING
        record_graffiti_points(popup->score.total, popup->score.bonus);
#else
        /* @bug once count + pending reaches SCORE_ROWS, the original writes
         * past points and bonus */
        GraffitiScore *score = (GraffitiScore *)find_task(TASK_GRAFFITI_SCORE);
        if (score) {
            score->points[score->count + score->pending] = popup->score.total;
            score->bonus[score->count + score->pending] = popup->score.bonus;
            score->pending++;
        }
#endif
    }
}

void finish_direct_popup(GraffitiPopup *popup)
{
    add_trick_points(popup->score.total);
}

int show_graffiti_hud(Player *player)
{
#ifdef NONMATCHING
    if (!player) {
        return 0;
    }
#endif
    if (attract_playback) {
        return 0;
    }
    if (player->flags & PLAYER_HIDE_SCORE) {
        return 0;
    }
    return 1;
}
