#include <assert.h>
#include "input/input.h"
#include "draw/render.h"
#include "player/player.h"
#include "task/event.h"
#include "task/scene.h"
#include "draw/fade.h"
#include "hud/hud_meters.h"
#include "sound/playback.h"
#include "menu/results.h"

void update_fade_task(Task *task);
Buttons buttons[4];
int tally_voice_frames[15], time_voice_ticks[15], result_camera_events[15];
signed char layout_flags[6][9] = {[2] = {[2] = 1, [3] = 1, [4] = 1},
                                  [4] = {[4] = 1}};

static HudTimer timer;
static Player player;
static HealthMeter meter;
static Task cans;
static FadeTask fade;
static int timer_mode, scene, group, scores, times, effects;

Task *find_task(int id)
{
    switch (id) {
    case 32:
        return &meter.task;
    case 33:
        return timer_mode ? &timer.task : 0;
    case 34:
        return &cans;
    case 106:
        return &player.task;
    case TASK_FADE:
        return &fade.task;
    default:
        assert(0);
        return 0;
    }
}

HudTimer *create_hud_timer(Task *parent, int mode)
{
    assert(parent);
    timer_mode = mode;
    return &timer;
}
Task *create_health_meter(Task *parent, int mode)
{
    assert(0);
    return 0;
}
Task *create_graffiti_meter(Task *parent, int mode)
{
    assert(0);
    return 0;
}
Task *create_fade_task_alt(Task *parent)
{
    assert(0);
    return 0;
}
void delete_task(Task *task)
{
    assert(0);
}
void show_menu_letterbox(Task *bars, float step)
{
    assert(step == 0.5F);
}
void njControl3D(unsigned flags)
{
    assert(0);
}
void njDrawPolygon(PolygonVertex *vertices, int count, int flags)
{
    assert(0);
}
void njFadeDisable(void)
{
    assert(0);
}
CameraParent *start_forced_camera_event(int id)
{
    assert(0);
    return 0;
}
int event_in_progress(void)
{
    return 0;
}
int stage_group(void)
{
    return group;
}
int stage_time_limit(void)
{
    return 90;
}
int get_play_state(void)
{
    return 1;
}
int request_scene(int id)
{
    scene = id;
    return 1;
}
int requested_scene(void)
{
    return scene;
}
int result_character(void)
{
    return 0;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *p, int bank, int id,
                         int channel)
{
    assert(type == 9 && !parent && !p && bank == 6 && id == 11 &&
           channel == -1);
    ++effects;
    return 0;
}

void rank_stage_score(StageResults *r, Player *p)
{
    assert(p == &player);
    r->rank = 3;
}
void rank_stage_time(StageResults *r, Player *p)
{
    assert(p == &player);
    r->rank = 4;
}
void record_stage_score(StageResults *r, Player *p)
{
    assert(p == &player && r->rank == 3);
    ++scores;
}
void record_stage_time(StageResults *r, Player *p)
{
    assert(p == &player && r->rank == 4);
    ++times;
}

int main(void)
{
    StageResults r = {.layout = 2};
    player.health = player.max_health = 20;
    player.spray_count = 2;
    timer.ticks = 317;
    update_results_task(&r);
    assert(r.state == 3);
    update_results_task(&r);
    for (int i = 1; i <= 14; ++i) {
        update_results_task(&r);
        assert(r.state == 4 && r.alpha == 8 * i &&
               r.color == (unsigned)r.alpha << 24);
    }
    update_results_task(&r);
    assert(r.state == 23 && r.color == 0x80000000 && r.alpha == 128);
    update_results_task(&r);
    assert(r.state == 23 && timer_mode == 1);
    update_results_task(&r);
    assert(r.state == 21 && r.time_bonus == 300);
    update_results_task(&r);
    assert(r.state == 25 && r.health_bonus == 6000);
    update_results_task(&r);
    assert(r.state == 12 && r.new_record && scores == 1 && !times);
    assert(r.graffiti_bonus == 200 && r.total == 6500);

    /* a tally tick moves at most 60 points of health bonus and 90 of time
     * bonus into displayed. a spray can's 100 points move only when r.ticks is
     * a multiple of 5 */
    r.ticks = 4;
    update_results_task(&r);
    assert(r.displayed == 150 && timer.ticks == 167 && effects == 1);
    assert(player.health == 19 && player.spray_count == 2);
    update_results_task(&r);
    assert(r.displayed == 400 && player.spray_count == 1 && timer.ticks == 17);
    for (int i = 2; i < 161; ++i) {
        update_results_task(&r);
    }
    assert(r.state == 12 && r.tally_done && r.displayed == r.total);
    update_results_task(&r);
    assert(r.state == 31 && r.motion_frame == 200 && !r.timer);
    for (int i = 0; i < 46; ++i) {
        update_results_task(&r);
    }
    assert(!fade.state);
    update_results_task(&r);
    assert(r.state == 14 && fade.state && fade.color == 0xff000000 &&
           fade.step == 0.04F);
    update_results_task(&r);
    assert(!scene);
    for (int i = 0; i < 26; ++i) {
        update_fade_task(&fade.task);
    }
    update_results_task(&r);
    assert(r.state == 15 && scene == 15);

    timer_mode = 0;
    timer.ticks = 300;
    r = (StageResults){.layout = 4, .state = 23};
    update_results_task(&r);
    assert(timer_mode == 2 && r.state == 23);
    update_results_task(&r);
    assert(r.state == 13 && r.new_record && times == 1 && scores == 1);
    assert(timer.ticks == 2400 && r.total == 2400);
    buttons[0].pressed = 4;
    update_results_task(&r);
    assert(r.state == 31 && r.motion_frame == 200);

    group = 3;
    r = (StageResults){0};
    update_results_task(&r);
    assert(r.state == 15 && scene == 14);
    return 0;
}
