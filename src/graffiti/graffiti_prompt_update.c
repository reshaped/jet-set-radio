/* a shown prompt grows each gesture in after its delay and shrinks it away
 * once made. the current gesture bobs. a dropped prompt falls away over
 * PROMPT_DROP_TICKS and deletes itself */
#include "timing.h"
#include "graffiti/graffiti_prompt.h"
#include "motion/angles.h"

/* the progress a gesture gains or loses each tick. a gesture grows in or
 * shrinks away over 0.4 seconds */
#define PROMPT_FADE_STEP (1.0F / (0.4F * GAME_TICKS_PER_SECOND))

/* the original reaches a gesture's fields through ITEM, offset bytes past
 * items[0]'s. it reaches the gesture's frame through FRAME, at cursor.
 * ITEM_CURSOR(i) is prompt plus i * sizeof(GesturePrompt), spelled in shifts as
 * the original's code computes it */
#define ITEM(type, field) (*(type *)((char *)&prompt->items->field + offset))
#ifdef __MWERKS__
#define FRAME_OFFSET ((unsigned)&((GraffitiPrompt *)0)->items->frame)
#else
#include <stddef.h>
#define FRAME_OFFSET offsetof(GraffitiPrompt, items[0].frame)
#endif
#define FRAME ((float *)(cursor + FRAME_OFFSET))
#define ITEM_CURSOR(i) ((char *)prompt + (((i) << 3) + (unsigned)(i)) * 8)
/* the current gesture bobs BOB_AMPLITUDE about BOB_RAISE above its place,
 * and a dropped prompt falls DROP_DISTANCE */
#define BOB_AMPLITUDE 5
#define BOB_RAISE 10
#define DROP_DISTANCE 200

#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_strength_reduction off
void update_graffiti_prompt(GraffitiPrompt *prompt)
{
#ifdef NONMATCHING
    int i, done;
    Player *player = (Player *)prompt->task.parent;
    if (!player) {
        player = (Player *)find_task(TASK_PLAYER);
    }
    if (!player || player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(&prompt->task);
        return;
    }
    switch (prompt->state) {
    case PROMPT_SHOW:
        done = 0;
        for (i = 0; i < prompt->count && i < PROMPT_CAPACITY; ++i) {
            GesturePrompt *item = &prompt->items[i];
            if (item->delay) {
                --item->delay;
            }
            if (!item->delay) {
                if (item->fading) {
                    if (item->progress > 0) {
                        item->progress -= PROMPT_FADE_STEP;
                    } else {
                        item->progress = 0;
                        item->hidden = 1;
                    }
                } else {
                    if (item->progress < 1) {
                        item->progress += PROMPT_FADE_STEP;
                    } else {
                        item->progress = 1;
                    }
                }
            }
            if (prompt->current >= i && !item->delay) {
                advance_motion(item->motion, &item->frame, MOTION_STEP,
                               MOTION_CLAMP);
            }
            if (prompt->current > i) {
                item->fading = 1;
            }
            if (prompt->current == i && !item->delay && item->progress == 1) {
                item->bob = njSin(prompt->timer) * BOB_AMPLITUDE - BOB_RAISE;
            } else {
                item->bob = 0;
            }
            if (item->hidden && !find_task(item->popup_id)) {
                ++done;
            }
            item->drop = 0;
            item->scale = njSin(item->progress * (int)ANGLE_QUARTER_TURN);
        }
        prompt->current = player->gesture_index;
        prompt->timer += PROMPT_BOB_STEP;
        if (done == prompt->count) {
            delete_task(&prompt->task);
        }
        break;
    case PROMPT_DROP:
        for (i = 0; i < prompt->count && i < PROMPT_CAPACITY; ++i) {
            GesturePrompt *item = &prompt->items[i];
            item->drop = njSin((prompt->timer * ANGLE_QUARTER_TURN) /
                               PROMPT_DROP_TICKS) *
                         DROP_DISTANCE;
            advance_motion(item->motion, &item->frame, MOTION_STEP,
                           MOTION_LOOP);
            item->bob = 0;
        }
        if (prompt->timer < PROMPT_DROP_TICKS) {
            ++prompt->timer;
        } else {
            delete_task(&prompt->task);
        }
        break;
    }
#else
    int i, done;
    unsigned offset;
    char *cursor;
    Player *player = (Player *)find_task(TASK_PLAYER);
    /* @bug player->state is read before player is tested for null */
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(&prompt->task);
        return;
    }
    if (player) {
        switch (prompt->state) {
        case PROMPT_SHOW:
            done = 0;
            for (i = 0, cursor = ITEM_CURSOR(i), offset = i; i < prompt->count;
                 cursor += sizeof(GesturePrompt),
                offset += sizeof(GesturePrompt), ++i) {
                if (ITEM(int, delay)) {
                    --ITEM(int, delay);
                }
                if (!ITEM(int, delay)) {
                    if (ITEM(int, fading)) {
                        if (ITEM(float, progress) > 0) {
                            ITEM(float, progress) -= PROMPT_FADE_STEP;
                        } else {
                            ITEM(float, progress) = 0;
                            ITEM(int, hidden) = 1;
                        }
                    } else {
                        if (ITEM(float, progress) < 1) {
                            ITEM(float, progress) += PROMPT_FADE_STEP;
                        } else {
                            ITEM(float, progress) = 1;
                        }
                    }
                }
                if (prompt->current >= i && !ITEM(int, delay)) {
                    advance_motion(ITEM(Motion *, motion), FRAME, MOTION_STEP,
                                   MOTION_CLAMP);
                }
                if (prompt->current > i) {
                    ITEM(int, fading) = 1;
                }
                if (prompt->current == i && !ITEM(int, delay) &&
                    ITEM(float, progress) == 1) {
                    ITEM(float, bob) =
                        njSin(prompt->timer) * BOB_AMPLITUDE - BOB_RAISE;
                } else {
                    ITEM(float, bob) = 0;
                }
                if (ITEM(int, hidden) && !find_task(ITEM(int, popup_id))) {
                    ++done;
                }
                ITEM(float, drop) = 0;
                ITEM(float, scale) =
                    njSin(ITEM(float, progress) * (int)ANGLE_QUARTER_TURN);
            }
            prompt->current = player->gesture_index;
            prompt->timer += PROMPT_BOB_STEP;
            if (done == prompt->count) {
                delete_task(&prompt->task);
            }
            break;
        case PROMPT_DROP: {
            unsigned offset;
            char *cursor;
            for (i = 0, cursor = ITEM_CURSOR(i), offset = i; i < prompt->count;
                 offset += sizeof(GesturePrompt),
                cursor += sizeof(GesturePrompt), ++i) {
                ITEM(float, drop) = njSin((prompt->timer * ANGLE_QUARTER_TURN) /
                                          PROMPT_DROP_TICKS) *
                                    DROP_DISTANCE;
                advance_motion(ITEM(Motion *, motion), FRAME, MOTION_STEP,
                               MOTION_LOOP);
                ITEM(float, bob) = 0;
            }
            if (prompt->timer < PROMPT_DROP_TICKS) {
                ++prompt->timer;
            } else {
                delete_task(&prompt->task);
            }
            break;
        }
        }
    } else {
        delete_task(&prompt->task);
    }
#endif
}
