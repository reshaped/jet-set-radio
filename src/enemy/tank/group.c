#include "enemy/tank/group.h"
#include "motion/angles.h"

#define GROUP(task) ((TankGroup *)(task))

void init_tank_group(Task *task)
{
    GROUP(task)->waypoint = 0;
    GROUP(task)->braking_distance = 0.0F;
    GROUP(task)->braking_ticks = 0;
    GROUP(task)->state = GROUP(task)->previous_state = TANK_GROUP_START;
    GROUP(task)->hits = 0;
    GROUP(task)->segment = create_segment(GROUP(task)->task.id);
}

void destroy_tank_group(Task *task)
{
    free_segment(GROUP(task)->segment);
    free_effect_id(task->id);
}

#pragma opt_propagation off
void update_tank_group(Task *task)
{
    ChainPoint *cursor;
    ChainPoint *member;
    int i;
    unsigned offset;

    if (GROUP(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }

    /* a column asked to stop drives on until draw_tank has culled every tank.
     * then the owner and each tank depart */
    if (GROUP(task)->owner->flags & ENEMY_STOP_REQUEST) {
        for (cursor = GROUP(task)->owner->chain; cursor;
             cursor = cursor->next) {
            if (!(cursor->flags & TANK_CULLED)) {
                break;
            }
        }
        if (cursor) {
            GROUP(task)->state = TANK_GROUP_ADVANCE_ROUTE;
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
    read_tank_ground(GROUP(task));
    tank_states[GROUP(task)->state](GROUP(task));
    check_tank_ground(task);

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&GROUP(task)->owner->position);
    rotate_y(GROUP(task)->owner->rotation.y + ANGLE_HALF_TURN);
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
