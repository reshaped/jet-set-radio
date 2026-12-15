#include "draw/matrix.h"
#include "motion/angles.h"
#include "enemy/squad/squad_member.h"
#include "sound/effect_ids.h"
#include "task/draw.h"
#include "collision/model.h"

#define GROUP(task) ((SquadGroup *)(task))

void init_squad_group(Task *task)
{
    GROUP(task)->previous_waypoint = 0;
    GROUP(task)->braking_distance = 0.0F;
    GROUP(task)->braking_ticks = 0;
    GROUP(task)->state = GROUP(task)->previous_state = FORMATION_START;
    GROUP(task)->segment = create_segment(GROUP(task)->task.id);
}

void destroy_squad_group(Task *task)
{
    free_segment(GROUP(task)->segment);
    free_effect_id(task->id);
}

#pragma opt_propagation off
void update_squad_group(Task *task)
{
    ChainPoint *cursor;
    ChainPoint *member;
    int i;
    unsigned offset;

    if (GROUP(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }

    /* a squad asked to stop leaves until draw_squad_member has culled every
     * member. then the owner and each member depart */
    if (GROUP(task)->owner->flags & ENEMY_STOP_REQUEST) {
        for (cursor = GROUP(task)->owner->chain; cursor;
             cursor = cursor->next) {
            if (!(cursor->flags & FORMATION_CULLED)) {
                break;
            }
        }
        if (cursor) {
            GROUP(task)->state = FORMATION_LEAVE;
        } else {
            GROUP(task)->owner->flags |= ENEMY_DEPARTED;
            for (cursor = GROUP(task)->owner->chain; cursor;
                 cursor = cursor->next) {
                cursor->flags |= ENEMY_DEPARTED;
            }
        }
    }

    if (GROUP(task)->state != GROUP(task)->previous_state) {
        GROUP(task)->phase = 0;
        GROUP(task)->ticks = 0;
        GROUP(task)->previous_state = GROUP(task)->state;
    }
    squad_group_states[GROUP(task)->state](task);

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&GROUP(task)->owner->position);
    rotate_y(GROUP(task)->owner->rotation.y + ANGLE_HALF_TURN);
    rotate_x(GROUP(task)->owner->rotation.x);
    rotate_z(GROUP(task)->owner->rotation.z);
    i = 0;
    member = GROUP(task)->owner->chain;
    if (member) {
        /* offset is member i's byte offset into owner->formation */
        offset = ((i << 1) + (unsigned)i) * sizeof(float);
        do {
            transform_point(
                (Vec3 *)((char *)GROUP(task)->owner->formation + offset),
                &member->goal);
            member = member->next;
            offset += sizeof(Vec3);
            ++i;
        } while (member);
    }
    njPopMatrixEx();
}
