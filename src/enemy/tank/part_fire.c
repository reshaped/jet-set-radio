#include "enemy/tank/part.h"
#include "effect/part_effect.h"

void tank_part_fire(Task *task)
{
    TankPart *part = (TankPart *)task;

    enemy_marker_requested = 1;
    if (!part->step) {
        part->motion = tank_part_motions[TANK_PART_CLIP_FIRE];
        part->frame = 0;
        part->timer = tank_part_timing.repeat_ticks;
        if (part->flags & ENEMY_AIM_PENDING) {
            PART_EFFECT(part, BEAM_HIT, 0, pop_result);
        } else {
            PART_EFFECT(part, BEAM_GROUND, 0, pop_result);
        }
        if (!part->attachment_motion) {
            part->attachment_motion = enemy_shared_motion_b;
            part->attachment_frame = 0;
            if (!part->sound) {
                part->sound =
                    play_enemy_sound(task, &part->position, TANK_PART_SFX_FIRE);
            }
        }
        ++part->step;
    }
    if (advance_motion(part->motion, &part->frame, 1, MOTION_CLAMP)) {
        if (--part->timer > 0) {
            return;
        }
        /* repeats counts the shots left after this one, so a burst is
         * repeat_count + 1 shots */
        if (part->repeats > 0) {
            part->step = 0;
            --part->repeats;
        } else {
            part->state = TANK_PART_AIM;
            part->step = 0;
            part->timer = tank_part_timing.interval;
            part->flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            if (part->sound) {
                delete_task(&part->sound->task);
                part->sound = 0;
            }
            if (part->attachment_motion) {
                part->attachment_motion = 0;
            }
        }
    }
    if (part->attachment_motion &&
        advance_motion(part->attachment_motion, &part->attachment_frame, 1,
                       MOTION_CLAMP)) {
        part->attachment_motion = 0;
    }
    turn_tank_part(part);
}
