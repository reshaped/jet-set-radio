#include "graffiti/graffiti.h"
#include "graffiti/graffiti_prompt.h"

void drop_graffiti_prompt(Player *player)
{
    unsigned i;
    GraffitiPrompt *prompt;

    prompt = (GraffitiPrompt *)find_task(player->prompt_task);
    if (prompt) {
        prompt->state = PROMPT_DROP;
        prompt->timer = 0;
        for (i = 0; i < prompt->count; i++) {
            prompt->items[i].model =
                dropped_gesture_models[prompt->items[i].gesture];
            prompt->items[i].motion =
                dropped_gesture_motions[prompt->items[i].gesture];
            prompt->items[i].frame = 0;
        }
    }
}

#ifdef NONMATCHING
static void update_graffiti_score_cb(Task *task)
{
    update_graffiti_score((GraffitiScore *)task);
}

static void draw_graffiti_score_cb(Task *task)
{
    draw_graffiti_score((GraffitiScore *)task);
}

static void init_graffiti_score_cb(Task *task)
{
    init_graffiti_score((GraffitiScore *)task);
}

static void finish_graffiti_score_cb(Task *task)
{
    finish_graffiti_score((GraffitiScore *)task);
}

static void update_direct_popup_cb(Task *task)
{
    update_graffiti_popup((GraffitiPopup *)task);
}

static void draw_direct_popup_cb(Task *task)
{
    draw_graffiti_popup((GraffitiPopup *)task);
}

static void init_direct_popup_cb(Task *task, void *arg)
{
    init_direct_popup((GraffitiPopup *)task, arg);
}

static void finish_direct_popup_cb(Task *task)
{
    finish_direct_popup((GraffitiPopup *)task);
}
#endif

void create_graffiti_score(Task *task)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent) {
#ifdef NONMATCHING
        create_task(parent, update_graffiti_score_cb, draw_graffiti_score_cb,
                    init_graffiti_score_cb, finish_graffiti_score_cb,
                    sizeof(GraffitiScore), TASK_GRAFFITI_SCORE, 0);
#else
        create_task(parent, (TaskCallback)update_graffiti_score,
                    (TaskCallback)draw_graffiti_score,
                    (TaskCallback)init_graffiti_score,
                    (TaskCallback)finish_graffiti_score, sizeof(GraffitiScore),
                    TASK_GRAFFITI_SCORE, 0);
#endif
    }
}

void award_direct_points(Player *player, int value)
{
    GraffitiPoints points;
    int id =
        find_free_task_id(player->prompt_task + 1, player->last_point_task);
    if (id > 0) {
        points.total = value;
        points.bonus = 0;
        points.points = value;
#ifdef NONMATCHING
        create_task_with_arg(&player->task, update_direct_popup_cb,
                             draw_direct_popup_cb, init_direct_popup_cb,
                             finish_direct_popup_cb, sizeof(GraffitiPopup), id,
                             &points, 0);
#else
        create_task_with_arg(&player->task, (TaskCallback)update_graffiti_popup,
                             (TaskCallback)draw_graffiti_popup,
                             (TaskInit)init_direct_popup,
                             (TaskCallback)finish_direct_popup,
                             sizeof(GraffitiPopup), id, &points, 0);
#endif
#ifdef NONMATCHING
    } else if (value) {
        add_trick_points(value);
#endif
    }
}

void activate_graffiti_score(Player *player)
{
    GraffitiScore *score = (GraffitiScore *)find_task(TASK_GRAFFITI_SCORE);
    if (show_graffiti_hud(player) && score) {
        score->active = 1;
    }
}
