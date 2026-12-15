#include <assert.h>
#include "camera/view_commands.h"
#include "collision/query.h"

void probe_player_view(PlayerView *, Player *);
void probe_view_ground(PlayerView *, Player *);

#define VIEW_ID 55

static PlayerView view;
static Player player;
static Hit hit;
static Segment sight, path, ground;
static int step;

static void check_point(Vec3 point, float x, float y, float z)
{
    assert(point.x == x && point.y == y && point.z == z);
}

float njUnitVector(Vec3 *direction)
{
    assert(step == 2);
    check_point(*direction, 3, 0, -4);
    direction->x /= 5;
    direction->z /= 5;
    ++step;
    return 5;
}

void register_segment(Segment *line, Vec3 *start, Vec3 *end, Hit **hits, int id,
                      int mask)
{
    assert(id == VIEW_ID && mask == 3);
    if (step == 0) {
        assert(line == &sight && hits == &view.sight_hits);
        assert(start == &player.upper_position &&
               end == &view.desired_position);
    } else if (step == 1) {
        assert(line == &path && hits == &view.path_hits);
        assert(start == &view.position && end == &view.desired_position);
    } else {
        assert(step == 3);
        assert(line == &ground && hits == &view.ground_hits);
        assert(start == &player.upper_position);
        check_point(*end, 28, 15, 6);
    }
    *hits = &hit;
    ++step;
}

int main(void)
{
    view.task.id = VIEW_ID;
    view.sight = &sight;
    view.path = &path;
    view.ground = &ground;
    view.desired_position = (Vec3){4, 100, 12};
    player.upper_position = (Vec3){7, 40, 8};
    player.position = (Vec3){10, 20, 30};

    view.active = 1;
    probe_player_view(&view, &player);
    assert(step == 2 && view.sight_hits == &hit && view.path_hits == &hit);
    probe_view_ground(&view, &player);
    assert(step == 4 && view.ground_hits == &hit);

    view.active = 0;
    probe_player_view(&view, &player);
    assert(!view.sight_hits && !view.path_hits && view.ground_hits == &hit);
    probe_view_ground(&view, &player);
    assert(!view.ground_hits && step == 4);
    return 0;
}
