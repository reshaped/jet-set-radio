#include "camera/view_commands.h"
#include "collision/segment_call.h"

void probe_player_view(PlayerView *view, Player *player)
{
    if (view->active) {
#ifdef __MWERKS__
        push_int_argument(VIEW_PROBE_MASK);
        push_int_argument(view->task.id);
        {
            Hit **hits = &view->sight_hits;
            Vec3 *start = &player->upper_position;
            segment_call()(view->sight, start, &view->desired_position, hits);
        }
        pop_argument_pair();
#else
        register_segment(view->sight, &player->upper_position,
                         &view->desired_position, &view->sight_hits,
                         view->task.id, VIEW_PROBE_MASK);
#endif
        SEGMENT_WITH_POP(pop_segment_arguments, view->path, &view->position,
                         &view->desired_position, &view->path_hits,
                         view->task.id, VIEW_PROBE_MASK);
    } else {
        view->sight_hits = 0;
        view->path_hits = 0;
    }
}
