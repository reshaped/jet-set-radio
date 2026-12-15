/* probe_reflection casts a segment 100 units straight down from the
 * skater's last probe position. it tests the surfaces in REFLECTION_MASK,
 * and leaves the position as it was */
#include <assert.h>
#include "player/player_reflection.h"

/* the surface mask, which probe_reflection.c keeps private */
#define REFLECTION_MASK 8

static Player player;
static Reflection reflection;
static Segment probe;
static Hit result;
static int calls;

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(segment == &probe && start == &player.previous_probe_position);
    assert(end != start && end->x == start->x && end->z == start->z);
    assert(end->y == start->y - 100.0F);
    assert(hits == &reflection.hits && id == 206 && mask == REFLECTION_MASK);
    *hits = &result;
    ++calls;
}

int main(void)
{
    reflection.probe = &probe;
    reflection.task.id = 206;
    player.previous_probe_position = (Vec3){10.5F, 20.0F, -5.25F};
    probe_reflection(&reflection, &player);
    assert(calls == 1 && reflection.hits == &result);
    assert(player.previous_probe_position.y == 20.0F);
    reflection.hits = 0;
    player.previous_probe_position.y = -42.5F;
    probe_reflection(&reflection, &player);
    assert(calls == 2 && reflection.hits == &result);
    assert(player.previous_probe_position.y == -42.5F);
    return 0;
}
