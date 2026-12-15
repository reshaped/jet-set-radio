#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "player/player.h"
#include "hud/trick_display.h"

int attract_playback;
int trick_points[TRICK_POINTS_COUNT];

static Player player;
static Task hud_root;
/* names[i] is the trick name of task id TASK_TRICK_NAME_FIRST + i */
static TrickName names[4];
static unsigned live, deleted, score_arg, name_arg;
static int parent_present, score_id, name_id;
static int lookups, scores, labels;

static void reset(void)
{
    memset(&player, 0, sizeof(player));
    memset(names, 0, sizeof(names));
    attract_playback = 0;
    parent_present = 1;
    score_id = TASK_TRICK_SCORE_LAST;
    name_id = TASK_TRICK_NAME_LAST;
    live = deleted = score_arg = name_arg = 0;
    lookups = scores = labels = 0;
}

void update_trick_score(TrickScore *t)
{
    (void)t;
}
void init_trick_score(TrickScore *t, unsigned n)
{
    (void)t;
    (void)n;
}
void draw_trick_score(TrickScore *t)
{
    (void)t;
}
void finish_trick_score(TrickScore *t)
{
    (void)t;
}
void update_trick_name(TrickName *t)
{
    (void)t;
}
void init_trick_name(TrickName *t, unsigned n)
{
    (void)t;
    (void)n;
}
void draw_trick_name(TrickName *t)
{
    (void)t;
}

Task *find_task(int id)
{
    ++lookups;
    if (id == TASK_HUD_ROOT) {
        return parent_present ? &hud_root : 0;
    }
    assert(id >= TASK_TRICK_NAME_FIRST && id <= TASK_TRICK_NAME_LAST);
    return live & (1U << (id - TASK_TRICK_NAME_FIRST))
               ? &names[id - TASK_TRICK_NAME_FIRST].task
               : 0;
}

void delete_task(Task *task)
{
    int i;
    for (i = 0; i < 4; ++i) {
        if (task == &names[i].task) {
            assert(live & (1U << i));
            deleted |= 1U << i;
            live &= ~(1U << i);
            return;
        }
    }
    assert(0);
}

int find_free_task_id(int first, int last)
{
    assert((first == TASK_TRICK_SCORE_FIRST && last == TASK_TRICK_SCORE_LAST) ||
           (first == TASK_TRICK_NAME_FIRST && last == TASK_TRICK_NAME_LAST));
    return first == TASK_TRICK_SCORE_FIRST ? score_id : name_id;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(parent == &hud_root && flags == 0);
    if (update == (TaskCallback)update_trick_score) {
        assert(id == score_id && id >= TASK_TRICK_SCORE_FIRST &&
               id <= TASK_TRICK_SCORE_LAST);
        assert(draw == (TaskCallback)draw_trick_score);
        assert(init == (TaskInit)init_trick_score);
        assert(destroy == (TaskCallback)finish_trick_score);
        assert(size == sizeof(TrickScore));
        score_arg = (unsigned)(uintptr_t)arg;
        ++scores;
    } else {
        assert(id == name_id && id >= TASK_TRICK_NAME_FIRST &&
               id <= TASK_TRICK_NAME_LAST);
        assert(size == sizeof(TrickName) && !destroy);
        assert(update == (TaskCallback)update_trick_name);
        assert(draw == (TaskCallback)draw_trick_name);
        assert(init == (TaskInit)init_trick_name);
        name_arg = (unsigned)(uintptr_t)arg;
        ++labels;
    }
    return 0;
}

static void test_guards(void)
{
    reset();
    player.combo_distance = 9.0F;
    attract_playback = 1;
    award_trick(&player, 0, TRICK_GRIND);
    attract_playback = 0;
    player.flags = PLAYER_HIDE_SCORE;
    award_trick(&player, 0, TRICK_GRIND);
    assert(lookups == 0 && player.combo == 0 && player.combo_distance == 9.0F);
}

static void test_scores(void)
{
    /* each trick kind's multiplier. a turn doesn't advance the combo */
    static const unsigned multiplier[] = {
        [TRICK_GRIND] = 1,      [TRICK_GRIND_ALT] = 1, [TRICK_AIR] = 3,
        [TRICK_DOUBLE_AIR] = 6, [TRICK_SPIN] = 3,      [TRICK_TURN] = 2,
        [TRICK_WALL_RIDE] = 1};
    unsigned k;

    reset();
    trick_points[1] = 77;
    for (k = 0; k < sizeof(multiplier) / sizeof(multiplier[0]); ++k) {
        player.combo = 1;
        player.combo_distance = 1.0F;
        award_trick(&player, 0x1a123, k);
        assert(score_arg == ((multiplier[k] << 16) | 77));
        assert(name_arg == ((k << 16) | 0xa123));
        assert(player.combo == (k == TRICK_TURN ? 1 : 2));
        assert(player.combo_distance == 0.0F);
    }
    assert(scores == 7 && labels == 7);

    /* combos at and past trick_points' last row score that row */
    score_id = TASK_TRICK_SCORE_FIRST + 3;
    name_id = TASK_TRICK_NAME_FIRST + 1;
    trick_points[TRICK_POINTS_COUNT - 1] = 244;
    player.combo = TRICK_POINTS_COUNT - 1;
    player.grind_trick_window = 1;
    award_trick(&player, 2, TRICK_GRIND);
    assert(score_arg == ((2U << 16) | 244));
    assert(player.combo == TRICK_POINTS_COUNT);
    award_trick(&player, 2, TRICK_GRIND_ALT);
    assert(score_arg == ((2U << 16) | 244));
    assert(player.combo == TRICK_POINTS_COUNT + 1 && scores == 9 &&
           labels == 9);
}

static void test_refresh(void)
{
    reset();
    /* live and deleted have a bit for each name. name 0 differs in kind and
     * name 3 in index. names 1 and 2 both match, and only name 1 stays. its
     * hold becomes TRICK_NAME_HOLD_TICKS, or TRICK_SHORT_HOLD_TICKS for a
     * turn */
    live = 15;
    names[1].kind = names[2].kind = names[3].kind = TRICK_GRIND_ALT;
    names[0].index = names[1].index = names[2].index = 2;
    award_trick(&player, 2, TRICK_GRIND_ALT);
    assert(deleted == 13 && live == 2 &&
           names[1].hold == TRICK_NAME_HOLD_TICKS);
    names[1].kind = TRICK_TURN;
    award_trick(&player, 2, TRICK_TURN);
    assert(names[1].hold == TRICK_SHORT_HOLD_TICKS && labels == 0 &&
           scores == 2);

    award_trick(&player, 3, TRICK_TURN);
    assert(!live && deleted == 15 && labels == 1 && scores == 3);
    assert(name_arg == ((TRICK_TURN << 16) | 3U));
}

static void test_missing_tasks(void)
{
    reset();
    parent_present = 0;
    award_trick(&player, 1, TRICK_GRIND_ALT);
    assert(scores == 0 && labels == 0 && player.combo == 1);

    parent_present = 1;
    score_id = -1;
    award_trick(&player, 1, TRICK_GRIND_ALT);
    assert(scores == 0 && labels == 1 && player.combo == 2);

    score_id = TASK_TRICK_SCORE_LAST;
    name_id = -1;
    award_trick(&player, 1, TRICK_GRIND_ALT);
    assert(scores == 1 && labels == 1 && player.combo == 3);
}

int main(void)
{
    test_guards();
    test_scores();
    test_refresh();
    test_missing_tasks();
    return 0;
}
