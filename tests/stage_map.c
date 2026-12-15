#include <assert.h>
#include <math.h>
#include <string.h>
#include "input/input.h"
#include "save/settings.h"
#include "task/scene.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "menu/garage_menu.h"
#include "event/letterbox.h"
#include "menu/stage_map.h"

GameSettings game_settings;
Buttons buttons[4];
Model **map_anchors[MAP_MARKERS];

static Scene scene;
static StageMap map;
static GarageMenu menu;
static FadeTask fade;
static Task bars;
static int starts, last_sound;

Task *find_task(int id)
{
    if (id == TASK_GARAGE) {
        return &menu.task;
    }
    if (id == TASK_SCENE) {
        return &scene.task;
    }
    assert(id == TASK_LETTERBOX);
    return &bars;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &menu.task && id == TASK_STAGE_MAP && flags == 0);
    assert(size == sizeof(map) && update == update_stage_map_task &&
           draw == draw_stage_map_task);
    assert(init == init_stage_map_task && destroy == destroy_stage_map_task);
    return &map.task;
}

void init_stage_map_task(Task *task)
{
}
void destroy_stage_map_task(Task *task)
{
}
void draw_stage_map(StageMap *map)
{
}
void njSetPerspective(int angle)
{
}
void select_garage_music(void)
{
}
void ensure_scene_loader(void)
{
    ++starts;
}
float game_sqrt(float x)
{
    return sqrtf(x);
}
int game_angle(float y, float x)
{
    return (int)(atan2f(y, x) * (32768.0F / 3.14159265F));
}
int start_graffiti_scan(int drive)
{
    assert(drive == 0);
    return 1;
}
Task *ensure_menu_letterbox(Task *parent)
{
    return &bars;
}
void show_menu_letterbox(Task *task, float step)
{
    assert(task == &bars && step == 0.5F);
}
void hide_menu_letterbox(Task *task, float step)
{
    assert(task == &bars && step == 0.5F);
}
void get_letterbox_bar(Bar *bar, int target)
{
    *bar = (Bar){0};
}
void set_letterbox_bar(Bar *bar, int target)
{
    assert(bar->limit == 86 && bar->depth == -2);
}
Task *create_fade_task(Task *parent)
{
    assert(parent == &map.task);
    return &fade.task;
}
void delete_task_reparent_child(Task *task)
{
    assert(task == &fade.task);
}
int get_fade_state(FadeTask *task)
{
    assert(task == &fade);
    return fade.state;
}

void begin_fade(FadeTask *task, unsigned color, float step)
{
    assert(task == &fade && color == 0xff000000);
    fade.step = step;
    fade.state = 1;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == 1 && bank == 0 && channel == -1);
    last_sound = sound;
    return 0;
}

static void tick(unsigned pressed, unsigned expected)
{
    buttons[0].pressed = pressed;
    update_stage_map_task(&map.task);
    assert(map.state == expected);
}

static void open_map(int cover)
{
    menu = (GarageMenu){0};
    map = (StageMap){0};
    scene = (Scene){0};
    scene.selection.stage_group = 99;
    scene.selected_skater = -1;
    menu.skater_select_mode = -1;
    starts = 0;
    last_sound = -1;
    map.show_cover = cover;
    tick(0, 1);
    assert(fade.step == -0.04F && map.scanning);
    assert(last_sound == (cover ? 14 : -1));
    tick(0, 1);
    assert(!map.scanning);
    fade.state = 0;
    tick(0, 2);
    tick(0, cover ? 4 : 3);
}

static void close_map(unsigned pressed)
{
    tick(pressed, 5);
    assert(fade.step == 0.04F);
    tick(0, 5);
    fade.state = 0;
    tick(0, 6);
    tick(0, 6);
}

static void destinations(void)
{
    /* a Jet Crush selects the skater whose ID is its group. stage index 2
     * selects the district's rival from story_rivals */
    static const int story_rivals[] = {10, 12, 11};
    int i;
    for (i = 0; i < MAP_MARKERS; ++i) {
        int group, index;
        open_map(0);
        map.selected = i;
        close_map(4);
        assert(last_sound == 1);
        if (i == MARKER_GRIND_CITY) {
            assert(menu.alternate_menu && menu.selection == 3);
            assert(starts == 0 && scene.selection.stage_group == 99);
            continue;
        }
        if (i < MARKER_BENTEN_5) {
            group = i / 4;
            index = i % 4;
        } else if (i < MARKER_SHIBUYA_GRAFFITI) {
            group = i == MARKER_BENTEN_5 ? 2 : 3;
            index = i == MARKER_BENTEN_5 ? 4 : 0;
        } else {
            group = (i - MARKER_SHIBUYA_GRAFFITI) / 3;
            index = TOKYO_JET_GRAFFITI + (i - MARKER_SHIBUYA_GRAFFITI) % 3;
        }
        assert(starts == 1 && menu.selection == 4 && !menu.alternate_menu);
        assert(scene.selection.stage_group == (unsigned)group &&
               scene.selection.stage_index == index);
        assert(menu.skater_select_mode ==
               (index == TOKYO_JET_CRUSH ? SELECT_WITH_RIVAL : SELECT_SOLO));
        assert(scene.selected_skater == (index == TOKYO_JET_CRUSH ? group
                                         : index == 2 ? story_rivals[group]
                                                      : -1));
    }
}

int main(void)
{
    Model markers[4] = {0};
    Model *models[4];
    int i;
    assert(create_stage_map_task(&menu.task) == &map.task);
    destinations();
    open_map(1);
    close_map(0);
    assert(menu.return_mode == 3 && menu.selection == 1 && !starts);

    open_map(0);
    memset(map.marker_states, MARKER_HIDDEN, sizeof(map.marker_states));
    for (i = 0; i < 4; ++i) {
        models[i] = &markers[i];
        map_anchors[i] = &models[i];
        map.marker_states[i] = i == 1 ? MARKER_HIDDEN : MARKER_OPEN;
        markers[i].position.x = (float)i;
    }
    /* the stick moves the cursor once, as menu.x crosses 63.5. the move
     * passes over the hidden marker */
    menu.x = 63;
    tick(0, 3);
    assert(map.selected == 0 && last_sound == -1);
    menu.x = 64;
    tick(0, 3);
    assert(map.selected == 2 && last_sound == 0);
    menu.previous_x = 64;
    tick(0, 3);
    assert(map.selected == 2);
    tick(64, 3);
    assert(map.selected == 0);
    /* the move also passes over a locked marker */
    map.marker_states[1] = MARKER_LOCKED;
    menu.previous_x = 0;
    tick(0, 3);
    assert(map.selected == 2 && last_sound == 0);
    menu.previous_x = 64;
    close_map(2);
    assert(menu.return_mode == 1 && menu.selection == 1 && last_sound == 3);
    assert(!starts && scene.selection.stage_group == 99);
    return 0;
}
