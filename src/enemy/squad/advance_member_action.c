#include "enemy/enemy_resources.h"
#include "enemy/squad/squad_member.h"
#include "enemy/squad/member_history_effect.h"
#include "enemy/history_height.h"

/* the beam starts this far above the member's position, in decimetres */
#define BEAM_ORIGIN_HEIGHT 10.0F

void advance_member_action(SquadMember *member)
{
    Vec3 position = member->point.position;
    Player *player;

    if (--member->action_timer > 0) {
        if ((unsigned)member->action_timer <=
            (unsigned)member->controller->action->warning_ticks) {
            if (!(member->point.flags & ENEMY_AIM_STARTED)) {
                unsigned index;
                float *height = POSITION_HEIGHT(position);
                index = sample_index(&enemy_history_index);
                position.y = read_height(height) + BEAM_ORIGIN_HEIGHT;
                AIM_AT_SAMPLE(position, 0, index, member->group->owner,
                              &member->aim_blocked);
                member->point.flags |= (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            } else if (member->point.flags & ENEMY_AIM_PENDING) {
                player = (Player *)find_task(TASK_PLAYER);
                if (member->aim_blocked || !enemy_can_target_player() ||
                    (player->state == PLAYER_STATE_SKATE &&
                     player->boost_timer)) {
                    /* the shot goes to the ground without a pending aim */
                    member->point.flags &= ~ENEMY_AIM_PENDING;
                } else {
                    enemy_marker_animation_requested = 1;
                }
            }
        }
        return;
    }
    position.y += BEAM_ORIGIN_HEIGHT;
    if (member->shot == ENEMY_FIRST_SHOT ||
        !(member->point.flags & ENEMY_AIM_PENDING)) {
        member->animation_started = 0;
        FIRE_AT_SAMPLE(position, 0, BEAM_GROUND, member->group->owner);
        member->shot = ENEMY_REPEAT_SHOT;
    } else {
        member->animation_started = 0;
        FIRE_AT_SAMPLE(position, 0, BEAM_HIT, member->group->owner);
    }
    if (member->repeats == member->controller->action->repeat_count) {
        if (member->overlay == STANCE_ANIM_BASE_START) {
            member->overlay = STANCE_ANIM_BASE_LOOP;
        } else {
            member->overlay = STANCE_ANIM_LAYER_LOOP;
        }
        member->effect_motion = enemy_shared_motion_b;
        member->effect_frame = 0.0F;
        if (!member->sound) {
            member->sound = play_enemy_sound(&member->task,
                                             &member->point.position, 0x80004);
        }
    }
    if (--member->repeats <= 0) {
        member->point.flags &= ~ENEMY_ATTACK_PENDING;
        member->point.flags &= ~ENEMY_ATTACK_REQUEST;
        member->action_timer = 0;
        member->point.flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
        if (member->sound) {
            delete_task(&member->sound->task);
            member->sound = 0;
        }
    } else {
        member->action_timer = member->controller->action->repeat_ticks;
    }
}
