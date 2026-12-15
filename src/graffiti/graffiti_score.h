#ifndef JGR_GRAFFITI_SCORE_H
#define JGR_GRAFFITI_SCORE_H

#include "task/queue.h"
#include "player/player.h"
#include "hud/trick_display.h"

/* SCORE_ROWS is the rows the score task holds */
enum { TASK_GRAFFITI_SCORE = 279, SCORE_ROWS = 10 };
/* the rows run down from SCORE_TOP, their right edges at SCORE_RIGHT */
#define SCORE_ROW_HEIGHT 32
#define SCORE_RIGHT 200
#define SCORE_TOP 96
#define SCORE_PAUSE_TICKS 20
#define SCORE_FLIGHT_TICKS 20

/* the score task. its first count rows are settled awards. the pending rows
 * after them are sequences whose popups have landed, each a total and its
 * bonus. timer counts down the pause before the task settles or pays its
 * rows. y is where the next row will sit, and a gesture's popup aims for
 * it */
typedef struct {
    Task task;
    int timer, active;
    float y;
    int count, pending;
    int points[SCORE_ROWS], bonus[SCORE_ROWS];
} GraffitiScore;

/* a popup's init argument. the popup shows points. a gesture's popup starts
 * at position, its digits centered on position.x. total and bonus are a
 * finished sequence's, or 0 in a popup that carries none. a gesture's popup
 * that ends with a nonzero total adds the two as a pending row. a direct
 * popup adds its total to the trick points when it ends, and ignores
 * position */
typedef struct {
    Vec3 position;
    int total, bonus, points;
} GraffitiPoints;

typedef struct {
    Task task;
    int direct, timer;
    float x, y, vx, vy, gravity;
    GraffitiPoints score;
} GraffitiPopup;

/* show value as a direct popup, which flies from below the screen's middle
 * to the score rows. the trick points gain value when the popup ends. the
 * popup takes a free task ID from player's prompt_task + 1 to
 * last_point_task. with none free, the original awards nothing, and the
 * port adds value at once */
void award_direct_points(Player *player, int value);
/* let the score task settle and pay its rows. nothing happens when
 * show_graffiti_hud is 0 or there is no score task */
void activate_graffiti_score(Player *player);
/* send a popup off for each gesture of player's prompt, showing the
 * gesture's points. the first gesture's popup is created last. it alone
 * carries the sequence's total and player's graffiti_bonus. the prompt
 * stops drawing its points. a gesture gets no popup when no task ID of
 * player's is free. if it is the first gesture, the original loses the
 * total, and the port records it. nothing happens without a prompt task */
void score_graffiti_prompt(Player *player);
/* make player's prompt fall away. its state turns PROMPT_DROP, and each
 * gesture takes its model and motion from dropped_gesture_models and
 * dropped_gesture_motions. nothing happens without a prompt task */
void drop_graffiti_prompt(Player *player);
/* start vibration pattern 14, unless attract playback runs or player lacks
 * PLAYER_VIBRATION */
void vibrate_graffiti_miss(Player *player);

/* the score task's callbacks. the task serves the skater, whose task ID is
 * TASK_PLAYER */
void init_graffiti_score(GraffitiScore *);
/* while the task is active, count timer down from SCORE_PAUSE_TICKS. a live
 * popup of the skater's sets timer back to SCORE_PAUSE_TICKS. when timer passes
 * 0 with rows pending, the pending rows fold into one settled row with their
 * bonuses. timer then starts over. when timer passes 0 with no rows pending,
 * the settled rows go to the trick points. the task then goes inactive. the
 * task deletes itself once the skater's state is PLAYER_STATE_FINISH or
 * PLAYER_STATE_STAGE_CLEAR. the original requires the skater's task, and the
 * port deletes the score task without it */
void update_graffiti_score(GraffitiScore *);
void draw_graffiti_score(GraffitiScore *);
/* add every row the task still holds to the trick points */
void finish_graffiti_score(GraffitiScore *);
/* the popup tasks' callbacks. each init takes a GraffitiPoints, which it
 * copies. a popup's parent must be its Player. the popup deletes itself
 * after SCORE_FLIGHT_TICKS, or once its Player's state is
 * PLAYER_STATE_FINISH or PLAYER_STATE_STAGE_CLEAR */
void init_graffiti_popup(GraffitiPopup *, void *);
void init_direct_popup(GraffitiPopup *, void *);
void update_graffiti_popup(GraffitiPopup *);
void draw_graffiti_popup(GraffitiPopup *);
void finish_graffiti_popup(GraffitiPopup *);
void finish_direct_popup(GraffitiPopup *);
/* return 0 during attract playback and for a Player with PLAYER_HIDE_SCORE,
 * and 1 otherwise. the original requires a Player, and the port returns 0
 * without one */
int show_graffiti_hud(Player *);
#ifdef NONMATCHING
/* add total and bonus as a pending row, or to the last row once the rows
 * are full. without a score task, add them to the trick points. only the
 * port has this */
void record_graffiti_points(int total, int bonus);
#endif

#endif
