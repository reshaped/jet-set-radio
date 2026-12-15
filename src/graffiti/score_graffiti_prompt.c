#include "graffiti/graffiti_prompt.h"
#include "system/member_offset.h"

/* ITEM(type, field) is that field of the item whose offset into items is bytes.
 * TAIL_POINTS is the points of the item whose offset is offset.
 * PAIR_POINTS(index) is the points of the item index items past that one. the
 * original adds each offset to an address in items[0], and the port indexes
 * items. the original's ITEM_OFFSET(index) is index * sizeof(GesturePrompt),
 * spelled in shifts as the original's code computes it */
#ifdef __MWERKS__
#define ITEM(type, field) (*(type *)((char *)&prompt->items->field + bytes))

#define ITEM_OFFSET(index) ((((index) << 3) + (unsigned)(index)) * 8)
#define PAIR_POINTS(index)                                                     \
    (((int *)((char *)&prompt->items[0].points +                               \
              offset))[(index) * sizeof(GesturePrompt) / sizeof(int)])
#define TAIL_POINTS (*(int *)((char *)points + offset))

#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
#pragma opt_common_subs off
#pragma opt_propagation off
#else
#define ITEM(type, field) (prompt->items[bytes / sizeof(GesturePrompt)].field)
#define ITEM_OFFSET(index) ((index) * sizeof(GesturePrompt))
#define PAIR_POINTS(index)                                                     \
    (prompt->items[offset / sizeof(GesturePrompt) + (index)].points)
#define TAIL_POINTS (prompt->items[offset / sizeof(GesturePrompt)].points)
#endif

#ifdef NONMATCHING
static void update_graffiti_popup_cb(Task *task)
{
    update_graffiti_popup((GraffitiPopup *)task);
}

static void draw_graffiti_popup_cb(Task *task)
{
    draw_graffiti_popup((GraffitiPopup *)task);
}

static void init_graffiti_popup_cb(Task *task, void *arg)
{
    init_graffiti_popup((GraffitiPopup *)task, arg);
}

static void finish_graffiti_popup_cb(Task *task)
{
    finish_graffiti_popup((GraffitiPopup *)task);
}
#endif

void score_graffiti_prompt(Player *player)
{
    GraffitiPoints score;
    int total;
    GraffitiPrompt *prompt;
    unsigned bytes;
    int row;
    int id;
    unsigned count_offset;
    int i, pair_limit, count;
#ifdef __MWERKS__
    int *points;
#endif
    unsigned offset;

    prompt = (GraffitiPrompt *)find_task(player->prompt_task);
    if (!prompt) {
        return;
    }
    prompt->draw_points = 0;

    /* total is the sum of every item's points. the loop takes two items a pass
     * while more than two remain. it then takes one a pass, as the original's
     * code does */
    total = 0;
    count = prompt->count;
    i = 0;
    if (count > 0) {
        pair_limit = count - 2;
        if (count > 2) {
            offset = 0;
            do {
                total += PAIR_POINTS(0);
                total += PAIR_POINTS(1);
                i += 2;
                offset += 2 * sizeof(GesturePrompt);
            } while (i < pair_limit);
        }
        goto prepare_remainder;
    next_score:
        total += TAIL_POINTS;
        ++i;
        offset += sizeof(GesturePrompt);
    check_remainder:
        if (i < count) {
            goto next_score;
        }
    }

    count_offset = MEMBER_OFFSET(GraffitiPrompt, count);
    for (row = 1, bytes = sizeof(GesturePrompt);
         row < *(int *)((char *)prompt + count_offset);
         bytes += sizeof(GesturePrompt), ++row) {
        id =
            find_free_task_id(player->prompt_task + 1, player->last_point_task);
        if (id > 0) {
            ITEM(int, popup_id) = id;
            score.position = ITEM(Vec3, position);
            score.total = 0;
            score.bonus = 0;
            score.points = ITEM(int, points);
#ifdef NONMATCHING
            create_task_with_arg(&player->task, update_graffiti_popup_cb,
                                 draw_graffiti_popup_cb, init_graffiti_popup_cb,
                                 finish_graffiti_popup_cb,
                                 sizeof(GraffitiPopup), id, &score, 0);
#else
            create_task_with_arg(&player->task,
                                 (TaskCallback)update_graffiti_popup,
                                 (TaskCallback)draw_graffiti_popup,
                                 (TaskInit)init_graffiti_popup,
                                 (TaskCallback)finish_graffiti_popup,
                                 sizeof(GraffitiPopup), id, &score, 0);
#endif
        }
    }
    id = find_free_task_id(player->prompt_task + 1, player->last_point_task);
    if (id > 0) {
        prompt->items[0].popup_id = id;
        score.position = prompt->items[0].position;
        score.total = total;
        score.bonus = player->graffiti_bonus;
        score.points = prompt->items[0].points;
#ifdef NONMATCHING
        create_task_with_arg(&player->task, update_graffiti_popup_cb,
                             draw_graffiti_popup_cb, init_graffiti_popup_cb,
                             finish_graffiti_popup_cb, sizeof(GraffitiPopup),
                             id, &score, 0);
#else
        create_task_with_arg(&player->task, (TaskCallback)update_graffiti_popup,
                             (TaskCallback)draw_graffiti_popup,
                             (TaskInit)init_graffiti_popup,
                             (TaskCallback)finish_graffiti_popup,
                             sizeof(GraffitiPopup), id, &score, 0);
#endif
#ifdef NONMATCHING
    } else if (total || player->graffiti_bonus) {
        record_graffiti_points(total, player->graffiti_bonus);
#endif
    }
    return;

prepare_remainder:
    offset = ITEM_OFFSET(i);
#ifdef __MWERKS__
    points = &prompt->items[0].points;
#endif
    goto check_remainder;
}
