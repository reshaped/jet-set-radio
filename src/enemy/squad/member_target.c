#include "enemy/enemy_groups.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/parachutist_member.h"
#include "enemy/squad/member_history_effect.h"

/* the shot and aim origins share one local at R15. CodeWarrior's arms of
 * AIM_AT_SAMPLE and FIRE_AT_SAMPLE reach each by its offset */
/* a shot and its aim start this far above the parachutist */
#define SHOT_HEIGHT 10.0F

typedef struct {
    Vec3 shot;
    Vec3 aim;
} Origins;

void parachutist_member_track_target(Task *task)
{
    Origins origins;
    unsigned index;

    enemy_marker_requested = 1;
    turn_enemy_member(task);
    if (--MEMBER(task)->action_timer > 0) {
        if ((unsigned)MEMBER(task)->action_timer <=
            PARACHUTIST(task)->timing->warning_ticks) {
            if (!(MEMBER(task)->point.flags & ENEMY_AIM_STARTED)) {
                origins.aim = MEMBER(task)->point.position;
                index = sample_index(&enemy_history_index);
                origins.aim.y += SHOT_HEIGHT;
                AIM_AT_SAMPLE(origins.aim, MEMBER_OFFSET(Origins, aim), index,
                              MEMBER(task)->group->enemy,
                              &MEMBER(task)->aim_blocked);
                MEMBER(task)->point.flags |=
                    (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            } else if (MEMBER(task)->point.flags & ENEMY_AIM_PENDING) {
                Player *player = (Player *)find_task(TASK_PLAYER);
                if (MEMBER(task)->aim_blocked || !enemy_can_target_player() ||
                    (player->state == PLAYER_STATE_SKATE &&
                     player->boost_timer)) {
                    MEMBER(task)->point.flags &= ~ENEMY_AIM_PENDING;
                } else {
                    enemy_marker_animation_requested = 1;
                }
                return;
            }
        }
    } else if (MEMBER(task)->point.flags & ENEMY_ATTACK_PENDING) {
        origins.shot = MEMBER(task)->point.position;
        origins.shot.y += SHOT_HEIGHT;
        if (MEMBER(task)->action_data[0] == ENEMY_FIRST_SHOT ||
            !(MEMBER(task)->point.flags & ENEMY_AIM_PENDING)) {
            FIRE_AT_SAMPLE(origins.shot, MEMBER_OFFSET(Origins, shot),
                           BEAM_GROUND, MEMBER(task)->group->enemy);
            MEMBER(task)->action_data[0] = ENEMY_REPEAT_SHOT;
        } else {
            FIRE_AT_SAMPLE(origins.shot, MEMBER_OFFSET(Origins, shot), BEAM_HIT,
                           MEMBER(task)->group->enemy);
        }
        if ((unsigned)MEMBER(task)->action_data[1] ==
            PARACHUTIST(task)->timing->repeat_count) {
            MEMBER(task)->animation = PARA_ANIM_EFFECT;
            MEMBER(task)->effect_motion = enemy_shared_motion_b;
            MEMBER(task)->frame = MEMBER(task)->effect_frame = 0;
            if (!MEMBER(task)->sound_b) {
                MEMBER(task)->sound_b = play_enemy_sound(
                    task, &MEMBER(task)->point.position, 0x7000d);
            }
        }
        if (--MEMBER(task)->action_data[1] <= 0) {
            MEMBER(task)->point.flags &= ~ENEMY_ATTACK_PENDING;
            MEMBER(task)->action_data[1] =
                PARACHUTIST(task)->timing->repeat_count;
            MEMBER(task)->action_timer =
                PARACHUTIST(task)->timing->initial_ticks;
            MEMBER(task)->point.flags &=
                ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
        } else {
            MEMBER(task)->action_timer =
                PARACHUTIST(task)->timing->repeat_ticks;
        }
    } else if (!(MEMBER(task)->group->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        MEMBER(task)->point.flags &= ~ENEMY_ATTACK_REQUEST;
        MEMBER(task)->state = PARA_FINISH_ACTION;
        MEMBER(task)->action_timer = 0;
    }
}
