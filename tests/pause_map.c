#include <assert.h>
#include <limits.h>
#include "menu/pause_menu.h"
#include "stages/group.h"

MapAreaLimits game_area_last = {{4, 4, 5}};
static AreaMessage message;
static RouteMarkerTask marker;
static GraffitiMeter meter;
static StageGroupTask stage;
static int active, area, state, level, stills, animations, resumed;

Task *find_task(int id)
{
    switch (id) {
    case TASK_STAGE:
        return active ? &stage.task : 0;
    case TASK_AREA_MESSAGE:
        return &message.task;
    case TASK_ROUTE_MARKER:
        return &marker.task;
    case TASK_GRAFFITI_METER:
        return &meter.task;
    default:
        assert(0);
        return 0;
    }
}

int get_stage_area(void)
{
    return area;
}
int get_stage_id(void)
{
    return 1;
}
int get_play_state(void)
{
    return state;
}
int resume_vibration(void)
{
    return ++resumed;
}
int njPushMatrix(NinjaMatrix *matrix)
{
    assert(!matrix && !level);
    return ++level;
}
int njPopMatrix(Uint32 count)
{
    assert(count == 1 && level == 1);
    return --level;
}
void rotate_z(int angle)
{
    assert(level && angle == 30);
}
void translate(float x, float y, float z)
{
    assert(level && z == 1);
}
void scale_matrix(float x, float y, float z)
{
    assert(level && x == y && z == 0.035F);
}

void draw_easy_model_depth(Model *model, float depth)
{
    assert(model && level && depth == -0.5F);
    ++stills;
}

void draw_easy_motion_offset(Model *model, Motion *motion, float frame, float x,
                             float y, float z)
{
    assert(model && level && motion && frame == 2);
    ++animations;
}

int main(void)
{
    MenuView view = {0};
    PauseMenu menu = {.view = &view, .frame = 12};
    Motion motion = {0};
    Model model = {0};
    Vec3 point = {0};

    message.visible = marker.visible = meter.notice_visible = 1;
    set_pause_hud_visible(0);
    assert(!message.visible && !marker.visible && !meter.notice_visible);
    destroy_pause_menu(&menu);
    assert(message.visible && marker.visible && meter.notice_visible &&
           resumed);

    assert(!pause_map_group());
    active = 1;
    stage.group = STAGE_BENTEN;
    assert(pause_map_group() == 2);
    assert(!pause_map_area(-1) && !pause_map_area(MULTI_AREA_GROUPS));
    /* in the port, a negative area shows the group's last area,
     * areas.last[group]. the original returns the negative area. play states
     * PLAY_UNUSED_7 and PLAY_JET_CRUSH also show the last area. a play state
     * of INT_MIN leaves the area as it is */
    area = -1;
    assert(pause_map_area(2) == 5);
    area = 1;
    state = INT_MIN;
    assert(pause_map_area(2) == 1);
    state = PLAY_UNUSED_7;
    assert(pause_map_area(2) == 5);

    /* a view scale of zero draws nothing. a motion of no frames draws the
     * still model */
    draw_pause_marker(&menu, 30, &model, &motion, 1, 1, point);
    assert(!level && !stills && !animations);
    view.scale = 1;
    draw_pause_marker(&menu, 30, &model, &motion, 1, 1, point);
    assert(!level && stills == 1 && !animations);
    motion.frames = 5;
    draw_pause_marker(&menu, 30, &model, &motion, 1, 1, point);
    assert(!level && stills == 1 && animations == 1);
    return 0;
}
