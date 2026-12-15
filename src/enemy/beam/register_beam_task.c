#include "enemy/ground_probe.h"
#include "enemy/beam/beam.h"

/* the ground probe starts PROBE_START_HEIGHT above the owner and ends
 * PROBE_END_DEPTH below next_position */
#define PROBE_START_HEIGHT 3.0F
#define PROBE_END_DEPTH 1.0F

void register_beam_task(Task *task)
{
    Vec3 start, end;
    if (BEAM(task)->owner->flags & (SNIPER_CULLED | ENEMY_HIDDEN)) {
        BEAM(task)->hits = 0;
        return;
    }
    if (BEAM(task)->state == SNIPER_MOVE_RETREAT) {
        start = BEAM(task)->owner->position;
        end = BEAM(task)->next_position;
        start.y += PROBE_START_HEIGHT;
        end.y -= PROBE_END_DEPTH;
        PROBE_GROUND(BEAM(task), start, end, 99);
    } else if (!BEAM(task)->variant) {
        register_body_motion(BEAM(task)->body, BEAM(task)->pose, 0.0F,
                             &BEAM(task)->hits, task->id, 0);
    } else {
        register_collision_motion(BEAM(task)->group, BEAM(task)->pose, 0.0F,
                                  &BEAM(task)->hits, task->id, 0);
    }
}
