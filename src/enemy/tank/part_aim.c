#include "timing.h"
#include "enemy/tank/part.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "effect/part_effect.h"

/* the opening clip's frame that the turret holds while it aims */
#define AIM_FRAME 20
/* the turret fires only at a skater this close, measured across the ground */
#define FIRE_RANGE 150
/* once its countdown ends with no skater in FIRE_RANGE, the turret closes if
 * TankPart.ticks has passed this */
#define OPEN_TIMEOUT (5 * GAME_TICKS_PER_SECOND)

void tank_part_aim(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    TankPart *part = (TankPart *)task;

#ifdef NONMATCHING
    if (!player) {
        return;
    }
#endif
    if (!part->step) {
        part->motion = tank_part_motions[TANK_PART_CLIP_OPEN];
        part->frame = AIM_FRAME;
        part->flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
        ++part->step;
    }
    turn_tank_part(part);
    if (part->timer-- > 0) {
        /* in the countdown's last warning_ticks ticks, one probe tests the
         * line to the skater. a shot fired while ENEMY_AIM_PENDING holds is
         * BEAM_HIT, and otherwise BEAM_GROUND. the flag clears once the line
         * proves blocked, or the skater can't be targeted or boosts */
        if ((unsigned)part->timer <= tank_part_timing.warning_ticks) {
            if (!(part->flags & ENEMY_AIM_STARTED)) {
                PART_EFFECT(part, BEAM_PROBE, &part->result, pop_argument);
                part->flags |= (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            } else if (part->flags & ENEMY_AIM_PENDING) {
                if (part->result || !enemy_can_target_player() ||
                    (player->state == PLAYER_STATE_SKATE &&
                     player->boost_timer)) {
                    part->flags &= ~ENEMY_AIM_PENDING;
                } else {
                    enemy_marker_animation_requested = 1;
                }
                return;
            }
        }
    } else {
        Vec3 delta = part->position;
        njSubVector(&delta, &player->position);
        if (game_sqrt(delta.x * delta.x + delta.z * delta.z) <= FIRE_RANGE) {
            part->state = TANK_PART_FIRE;
            part->step = 0;
            part->repeats = tank_part_timing.repeat_count;
        } else if (part->ticks > OPEN_TIMEOUT) {
            part->state = TANK_PART_CLOSE;
            part->step = 0;
            part->flags |= TANK_PART_REQUEST_EXIT;
        }
    }
}
