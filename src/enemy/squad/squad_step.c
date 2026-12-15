#pragma opt_common_subs off
#include "timing.h"
#include "motion/angles.h"
#include "enemy/squad/squad_member.h"

/* a member in STANCE_POLL rolls into its turns, by its last move's yaw change
 * times a gain. the gain is ROLL_GAIN at rest and falls linearly with speed,
 * to none at 50 km/h. target_rotation.z moves toward the roll by at most
 * ROLL_STEP a tick, 7 degrees */
#define ROLL_FADE_SPEED (4.62962961F * MOTION_STEP)
#define ROLL_GAIN 12.8602829F
#define ROLL_STEP 0x4fa

void step_squad_member(SquadMember *member)
{
    if (member->state == STANCE_WAIT_FOR_TURN || member->state == STANCE_TURN) {
        if (!member->hits) {
            member->point.position = member->next_position;
        }
    } else {
        member->point.position = member->next_position;
        if (member->state == STANCE_POLL) {
            int turn = signed_angle_difference(member->previous_yaw,
                                               member->point.rotation.y);
            int roll = turn * ((ROLL_FADE_SPEED - member->point.speed) /
                               ROLL_FADE_SPEED * ROLL_GAIN);
            if (roll >= ANGLE_QUARTER_TURN) {
                roll = ANGLE_QUARTER_TURN;
            }
            member->target_rotation.z =
                step_angle(member->target_rotation.z, roll, ROLL_STEP);
        }
    }
}
