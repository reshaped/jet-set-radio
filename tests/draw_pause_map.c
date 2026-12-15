#include <assert.h>
#include "menu/pause_menu.h"
#include "enemy/enemy_tracking.h"
#include "player/player.h"
#include "stages/stage_targets.h"
#include "save/settings.h"

#define MAP_RESOURCES 112
#define SKATERS 4
#define ENEMIES 5

MapOverview game_menu_last = {{4, 4, 5, -1, -1, -1}};
static Model models[MAP_RESOURCES];
static Motion motions[MAP_RESOURCES];
Model *pause_map_models[MAP_RESOURCES];
Motion *pause_map_motions[MAP_RESOURCES];
static Player players[SKATERS];
static PauseMenu menu;
static MenuView map;
static EnemyPoint enemies[ENEMIES];
enum { LAST_TARGET = 300 };
static StageTarget targets[LAST_TARGET + 1];
static TargetState painted, blank;
static StageObject object;
static int stage, state, shown, drawn, areas, missing, level;
static int captured, restored;
static int expected[32];

Task *find_task(int id)
{
    assert(id >= TASK_PLAYER && id < TASK_PLAYER + SKATERS);
    if (id == missing) {
        return 0;
    }
    return (Task *)&players[id - TASK_PLAYER];
}

void njSetScreen(RenderScreen *s)
{
    assert(!level && s->dist == 500 && s->w == 640 && s->h == 480);
    assert(s->cx == (shown ? 320 : 17));
    assert(s->cy == (shown ? 240 : 33));
    assert(restored == shown);
    ++shown;
}
void njGetMatrix(float m[4][4])
{
    assert(shown == 1 && !captured && !level);
    captured = 1;
    m[2][2] = 7;
}
void njSetMatrix(float m[4][4], float saved[4][4])
{
    assert(captured && !restored && !level);
    assert(!m && saved[2][2] == 7);
    restored = 1;
}
void njInitView(View *view)
{
    view->roll = 1;
}
void njSetView(View *view)
{
    assert(view->roll == 1);
}
void njControl3D(unsigned flags)
{
    assert(flags == 0);
}
void njCnkSetEasyLight(float x, float y, float z)
{
    assert(x == 1 && y == 1 && z == 1);
}
void njCnkSetEasyLightIntensity(float i, float a)
{
    assert(i == 0.5F && a == 0.25F);
}
void njCnkSetEasyLightColor(float r, float g, float b)
{
    assert(r == 1 && g == 1 && b == 1);
}
int njPushMatrix(float (*m)[16])
{
    assert(!m && level == 0);
    ++level;
    return 1;
}
int njPopMatrix(unsigned count)
{
    assert(level == 1 && count == 1);
    --level;
    return 1;
}
void translate(float x, float y, float z)
{
    assert(level == 1 && x == 0 && y == 0 && z == 90);
}
void scale_matrix(float x, float y, float z)
{
    assert(level == 1 && x == 2 && y == x && z == x);
}
void draw_easy_model_depth(Model *model, float depth)
{
    assert(level && depth == -0.5F && model == &models[9]);
    ++drawn;
}

EnemyPoint *get_enemy_points(int *count)
{
    *count = ENEMIES;
    return enemies;
}

int get_play_state(void)
{
    return state;
}
int get_stage_id(void)
{
    return stage;
}

StageTarget *required_target_at(int area, int index)
{
    assert(area >= 0 && area < TARGET_AREA_COUNT && index == 0);
    assert(!(areas & (1 << area)));
    areas |= 1 << area;
    object.position = (Vec3){area, LAST_TARGET, 100};
    return targets;
}

static int markers, target_areas, enemy_index;
void draw_pause_marker(PauseMenu *m, int angle, Model *model, Motion *motion,
                       float size, float depth, Vec3 p)
{
    assert(markers < 15 && m == &menu && drawn == 1 && level);
    int offset = expected[markers++];
    assert(model == &models[offset / 4]);
    if (offset == 0x190) {
        assert(angle == 0 && !motion && depth == 0);
        assert(size == ((state == PLAY_UNUSED_7 || state == PLAY_JET_CRUSH)
                            ? 0.48F
                            : 0.32F));
        assert(p.x >= 0 && p.x < 6 && p.x == (int)p.x);
        assert(p.y == LAST_TARGET && p.z == 100);
        int bit = 1 << (int)p.x;
        assert((areas & bit) && !(target_areas & bit));
        target_areas |= bit;
    } else {
        assert(size == 0.25F);
        assert(motion == (offset < 8 ? 0 : &motions[offset / 4 + 1]));
        if (depth == 0.4F) {
            assert(enemy_index < ENEMIES &&
                   p.x == enemies[enemy_index].position.x);
            assert(angle == 0 && p.y == 19 && p.z == -1);
            ++enemy_index;
        } else {
            assert(angle == 30 + p.x && p.y == 20 && p.z == 0);
            assert(depth == (offset ? 0.145F : 0.3F));
        }
    }
}

/* player and the next three give each skater's marker model as a byte
 * offset. -1 means none draws. all_areas expects targets in every area, not
 * only in menu.area */
static void check(int player, int second, int third, int fourth, int all_areas)
{
    int i, n = 0;
    int offsets[] = {player, second, third, fourth, 0x180,
                     0x1ac,  0x1ac,  0x1ac, 0x188};
    for (i = 0; i < 9; ++i) {
        if (offsets[i] >= 0) {
            expected[n++] = offsets[i];
        }
    }
    for (i = 0; i < (all_areas ? 6 : 1); ++i) {
        expected[n++] = 0x190;
    }
    enemy_index = 0;
    markers = drawn = shown = areas = target_areas = 0;
    captured = restored = 0;
    draw_pause_map(&menu);
    assert(markers == n && enemy_index == ENEMIES && shown == 2 && !level);
    assert(areas == (all_areas ? 63 : 1 << menu.area));
    assert(target_areas == areas);
}

int main(void)
{
    int i;
    int attributes[] = {17, 13, 15, 32, 1};
    Model *floor = &models[9];
    Model **parts[] = {&floor, 0};
    for (i = 0; i < MAP_RESOURCES; ++i) {
        pause_map_models[i] = &models[i];
        pause_map_motions[i] = &motions[i];
    }
    for (i = 0; i < SKATERS; ++i) {
        players[i].flags = PLAYER_SECONDARY;
        players[i].angle = 30 + i;
        players[i].character = 9 + i;
        players[i].position = (Vec3){i, 20, 0};
    }
    for (i = 0; i < ENEMIES; ++i) {
        enemies[i].attribute = attributes[i];
        enemies[i].position = (Vec3){i, 19, -1};
    }
    for (i = 0; i < LAST_TARGET; ++i) {
        targets[i].task.next = &targets[i + 1].task;
        targets[i].required = 1;
        targets[i].state = &painted;
        targets[i].object = &object;
    }
    targets[1].required = 0;
    targets[1].state = &blank;
    targets[2].state = 0;
    targets[3].object = 0;
    targets[3].state = &blank;
    targets[LAST_TARGET].required = 1;
    targets[LAST_TARGET].state = &blank;
    targets[LAST_TARGET].object = &object;
    painted.completed = 1;
    map.position = (Vec3){17, 33, 90};
    map.scale = 2;
    map.models = parts;
    menu.view = &map;
    menu.area = 5;
    check(0, 0x194, 0x19c, 0x1a4, 0);

    missing = TASK_PLAYER;
    check(-1, 0x194, 0x19c, 0x1a4, 0);
    missing = 0;
    players[1].character = SKATER_POISON_JAM_ALT;
    players[2].character = SKATER_PIRANHA;
    players[3].flags |= PLAYER_FINISH_ON_TAG;
    players[3].stage_target = &painted;
    state = PLAY_UNUSED_7;
    menu.area = 4;
    check(0, 0x194, 4, -1, 1);

    menu.group = STAGE_FINAL;
    players[1].flags = 0;
    missing = TASK_PLAYER + 2;
    players[3].stage_target = &blank;
    state = PLAY_JET_CRUSH;
    stage = PROGRESS_BENTEN_2;
    check(-1, -1, -1, 0x1a4, 1);

    /* the skater markers blink off for the second half of each second */
    menu.frame = GAME_TICKS_PER_SECOND / 2;
    menu.group = STAGE_SHIBUYA;
    menu.mode = PAUSE_COMPACT;
    menu.area = 3;
    stage = 0;
    check(-1, -1, -1, -1, 1);
    shown = 0;
    menu.group = -1;
    draw_pause_map(&menu);
    menu.group = STAGE_SHIBUYA;
    map.scale = 0;
    draw_pause_map(&menu);
    assert(!shown && !level);
    return 0;
}
