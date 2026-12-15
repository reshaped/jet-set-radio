#include <assert.h>
#include "graffiti/graffiti_prompt.h"

void score_graffiti_prompt(Player *);

static Player player;
static GraffitiPrompt prompt;
static Task popup;
static int visible, ids[3], lookups, created;
static GraffitiPoints scores[3];

Task *find_task(int id)
{
    assert(id == player.prompt_task);
    return visible ? &prompt.task : 0;
}

int find_free_task_id(int first, int last)
{
    assert(!prompt.draw_points && lookups < 3);
    assert(first == player.prompt_task + 1 && last == player.last_point_task);
    return ids[lookups++];
}

void update_graffiti_popup(GraffitiPopup *task)
{
    (void)task;
}
void draw_graffiti_popup(GraffitiPopup *task)
{
    (void)task;
}
void finish_graffiti_popup(GraffitiPopup *task)
{
    (void)task;
}
void init_graffiti_popup(GraffitiPopup *task, void *arg)
{
    (void)task;
    (void)arg;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(parent == &player.task && !flags && size == sizeof(GraffitiPopup));
    assert(id > 0 && id == ids[lookups - 1] && created < 3);
    assert(update == (TaskCallback)update_graffiti_popup);
    assert(draw == (TaskCallback)draw_graffiti_popup);
    assert(init == (TaskInit)init_graffiti_popup);
    assert(destroy == (TaskCallback)finish_graffiti_popup);
    scores[created++] = *(GraffitiPoints *)arg;
    return &popup;
}

static void reset_prompt(int count)
{
    int i;

    prompt.count = count;
    prompt.draw_points = 1;
    lookups = created = 0;
    for (i = 0; i < 3; ++i) {
        prompt.items[i].points = (i + 1) * 10;
        prompt.items[i].position = (Vec3){i, i + 1, i + 2};
        prompt.items[i].popup_id = -1;
        ids[i] = player.prompt_task + 1 + i;
    }
}

static void check_popup(int order, int row, int total)
{
    GraffitiPoints *score = &scores[order];
    GesturePrompt *item = &prompt.items[row];

    assert(score->points == item->points && score->total == total);
    assert(score->bonus == (row ? 0 : player.graffiti_bonus));
    assert(score->position.x == item->position.x &&
           score->position.y == item->position.y);
    assert(score->position.z == item->position.z);
}

int main(void)
{
    int count;

    player.prompt_task = 200;
    player.last_point_task = 203;
    player.graffiti_bonus = 4;
    reset_prompt(3);
    score_graffiti_prompt(&player);
    assert(prompt.draw_points && !lookups && !created);

    visible = 1;
    for (count = 1; count <= 3; ++count) {
        int i;
        reset_prompt(count);
        score_graffiti_prompt(&player);
        assert(!prompt.draw_points && lookups == count && created == count);
        for (i = 1; i < count; ++i) {
            assert(prompt.items[i].popup_id == ids[i - 1]);
            check_popup(i - 1, i, 0);
        }
        assert(prompt.items[0].popup_id == ids[count - 1]);
        check_popup(count - 1, 0, count * (count + 1) * 5);
    }

    /* row 1 finds no free task ID and gets no popup. its points still count
     * in the total that row 0's popup carries */
    reset_prompt(3);
    ids[0] = -1;
    score_graffiti_prompt(&player);
    assert(lookups == 3 && created == 2 && prompt.items[1].popup_id == -1);
    check_popup(0, 2, 0);
    check_popup(1, 0, 60);

    /* a returned ID of 0 also means none is free, so row 0 gets no popup */
    reset_prompt(2);
    ids[1] = 0;
    score_graffiti_prompt(&player);
    assert(lookups == 2 && created == 1 && prompt.items[0].popup_id == -1);
    check_popup(0, 1, 0);

    /* a prompt with no gestures still gets row 0's popup, with a total of 0 */
    reset_prompt(0);
    score_graffiti_prompt(&player);
    assert(lookups == 1 && created == 1);
    check_popup(0, 0, 0);
    return 0;
}
