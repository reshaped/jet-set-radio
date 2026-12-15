#include "draw/matrix.h"
#include "collision/segment_call.h"
#include "enemy/squad/enemy_member.h"

void register_member_action_segment(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Vec3 start = m->next_position;
    Vec3 end;

    if (m->grab_slot == 0) {
        transform_point(&m->action_offsets[0], &m->next_position);
    } else {
        transform_point(&m->action_offsets[1], &m->next_position);
    }
    end = m->next_position;
    start.y += 5;
    end.y -= 1;
    REGISTER_LOCAL_SEGMENT(m->segment, LOCAL_POINT(start, 1),
                           LOCAL_POINT(end, 0), &m->hits, task->id, 99);
}
