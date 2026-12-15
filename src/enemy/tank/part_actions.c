#include "enemy/enemy_tracking.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/tank/part.h"

static inline Vec3 *player_sample(unsigned index)
{
    unsigned component = index * 2;
    component += index;
    return (Vec3 *)((char *)enemy_player_history + component * sizeof(float));
}

void tank_part_close(Task *task)
{
    TankPart *part = (TankPart *)task;

    if (!part->step) {
        if (part->flags & TANK_PART_REQUEST_EXIT) {
            return;
        }
        part->motion = tank_part_motions[TANK_PART_CLIP_CLOSE];
        part->frame = 0;
        ++part->step;
    }
    if (advance_motion(part->motion, &part->frame, 1, MOTION_CLAMP)) {
        part->flags |= (TANK_PART_FINISHED | ENEMY_HIDDEN | ENEMY_DEPARTED);
    }
    part->yaw = step_angle(part->yaw, 0, TANK_PART_TURN_STEP);
}

#pragma opt_common_subs off
void turn_tank_part(TankPart *part)
{
    int target;
    Vec3 offset;
    Angles angles;
    if (part->history_delay >= PLAYER_HISTORY) {
        part->history_index = enemy_history_index + 1;
        if (part->history_index >= PLAYER_HISTORY) {
            part->history_index = 0;
        }
    } else {
        part->history_index = enemy_history_index - part->history_delay;
        if (part->history_index < 0) {
            part->history_index += PLAYER_HISTORY;
        }
    }

    offset = *player_sample(part->history_index);
    njSubVector(&offset, &part->position);
    offset.y = 0;
    aim_toward_vector(&angles, &offset, ANGLE_HALF_TURN);
    target = angles.y;
    angles_to_vector(&part->rotation, &offset);
    aim_toward_vector(&angles, &offset, ANGLE_HALF_TURN);
    part->yaw = step_angle(part->yaw, target - angles.y, TANK_PART_TURN_STEP);
}
