#include "enemy/pedestrians/npc_route.h"
#include "collision/segment_call.h"

void probe_npc_ground(Task *task)
{
    RouteNpc *npc = NPC(task);
    Vec3 start, end;

    if ((npc->speed == 0.0F && npc->vertical_speed == 0.0F) ||
        (npc->flags & NPC_CULLED)) {
        npc->hits = 0;
        return;
    }
    start = npc->position;
    end = npc->next;
    start.y += 3.0F;
    end.y -= 1.0F;
#ifdef __MWERKS__
    /* REGISTER_LOCAL_SEGMENT spelled out, with &npc->hits taken before the end
     * point */
    push_int_argument(99);
    push_int_argument(npc->task.id);
    {
        Hit **hits = &npc->hits;
        Vec3 *endpoint = LOCAL_POINT(end, 0);
        segment_call()(npc->segment, LOCAL_POINT(start, 1), endpoint, hits);
    }
    pop_argument_pair();
#else
    register_segment(npc->segment, &start, &end, &npc->hits, npc->task.id, 99);
#endif
}
