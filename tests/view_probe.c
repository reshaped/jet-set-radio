#include <assert.h>
#include "camera/view_commands.h"
#include "collision/contact.h"

void update_view_probe(PlayerView *view, Player *player);

#define VIEW_ID 55
/* the probe's length: its ends differ by 2 in x and 30 in y */
#define PROBE_LENGTH 30.066593F

static PlayerView view;
static Player player;
static Segment probe;
static Hit hit;
static SegmentHit contact;
static int phase;

static void check_vector(Vec3 v, float x, float y, float z)
{
    assert(v.x == x && v.y == y && v.z == z);
}

float njUnitVector(Vec3 *v)
{
    if (phase == 0) {
        check_vector(*v, 4, 0, 0);
        v->x = 1;
        phase = 1;
        return 4;
    }
    assert(phase == 2 && v == &view.probe_direction);
    check_vector(*v, -2, -30, 0);
    v->x /= PROBE_LENGTH;
    v->y /= PROBE_LENGTH;
    phase = 3;
    return PROBE_LENGTH;
}

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(phase == 1 && segment == &probe && hits == &view.probe_hits);
    assert(id == VIEW_ID && mask == 3);
    check_vector(*start, 3, 20, 30);
    check_vector(*end, 5, 50, 30);
    *hits = 0;
    phase = 2;
}

static void tick(void)
{
    phase = 0;
    update_view_probe(&view, &player);
    assert(phase == 3 && view.probe_active == 1 && !view.probe_hits);
    check_vector(view.probe_position, 5, 50, 30);
    check_vector(view.probe_direction, -2 / PROBE_LENGTH, -30 / PROBE_LENGTH,
                 0);
}

int main(void)
{
    view.task.id = VIEW_ID;
    view.probe = &probe;
    view.desired_position = (Vec3){8, 50, 2};
    player.position = (Vec3){10, 20, 30};
    player.upper_position = (Vec3){4, 26, 2};
    tick();
    assert(!view.use_alternate);

    view.alternate.roll = 123;
    tick();
    assert(view.use_alternate == 1 && view.alternate.roll == 0);
    assert(view.alternate.angle == 0x3555);
    check_vector(view.alternate.position, 5, 50, 30);
    check_vector(view.alternate.direction, -2 / PROBE_LENGTH,
                 -30 / PROBE_LENGTH, 0);

    view.probe_position = (Vec3){1, 2, 3};
    view.probe_hits = &hit;
    tick();
    check_vector(view.alternate.position, 1, 2, 3);

    view.probe_hits = &hit;
    hit.data = &contact;
    contact.point = (Vec3){4, 5, 6};
    view.probe_direction = (Vec3){0, 0, 1};
    tick();
    check_vector(view.alternate.position, 4, 5, 6);
    check_vector(view.alternate.direction, 0, 0, 1);
    return 0;
}
