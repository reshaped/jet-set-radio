#include "enemy/vehicle/enemy_vehicle_init.h"
#include "enemy/squad/member_history_effect.h"
#include "enemy/history_height.h"
#include "enemy/squad/member_action_sound.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
/* FIRE_AT_SAMPLE's third argument is a BeamMode. a volley's first shot
 * fires as BEAM_GROUND, and so does every shot while ENEMY_AIM_PENDING
 * is clear. the others fire as BEAM_HIT. a blocked probe, an
 * untargetable skater or a boost clears ENEMY_AIM_PENDING */
void vehicle_action_track_target(Task *task)
{
    Vehicle *v = VEHICLE(task);
    Vec3 position = v->point.position;
    Player *player;

    enemy_marker_requested = 1;
    update_vehicle_aim(v);
    if (--v->delay > 0) {
        if ((unsigned)v->delay <=
            (unsigned)v->controller->action->warning_ticks) {
            if (!(v->point.flags & ENEMY_AIM_STARTED)) {
                unsigned index;
                float *height = POSITION_HEIGHT(position);
                index = sample_index(&enemy_history_index);
                position.y = read_height(height) + 10.0F;
                AIM_AT_SAMPLE(position, 0, index, v->group->enemy,
                              &v->aim_blocked);
                v->point.flags |= (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            } else if (v->point.flags & ENEMY_AIM_PENDING) {
                player = (Player *)find_task(TASK_PLAYER);
                if (v->aim_blocked || !enemy_can_target_player() ||
                    (player->state == PLAYER_STATE_SKATE &&
                     player->boost_timer)) {
                    v->point.flags &= ~ENEMY_AIM_PENDING;
                } else {
                    enemy_marker_animation_requested = 1;
                }
                return;
            }
        }
    } else if (v->point.flags & VEHICLE_READY_TO_FIRE) {
        v->state = VEHICLE_ANIM_FIRE;
        position.y += 10.0F;
        if (v->index == ENEMY_FIRST_SHOT ||
            !(v->point.flags & ENEMY_AIM_PENDING)) {
            v->started = 0;
            FIRE_AT_SAMPLE(position, 0, BEAM_GROUND, v->group->enemy);
            v->index = ENEMY_REPEAT_SHOT;
        } else {
            v->started = 0;
            FIRE_AT_SAMPLE(position, 0, BEAM_HIT, v->group->enemy);
        }
        if (!v->sound) {
#ifdef __MWERKS__
            SoundEffect *sound;
            push_variant(1);
            sound = cue_sound()(task, &v->point.position, v->group->enemy->type,
                                ENEMY_CUE_ATTACK);
            pop_argument();
            v->sound = sound;
#else
            v->sound = play_enemy_cue_sound(task, &v->point.position,
                                            v->group->enemy->type,
                                            ENEMY_CUE_ATTACK, 1);
#endif
        }
        if (--v->repeats <= 0) {
            v->point.flags &= ~ENEMY_ATTACK_PENDING;
            v->point.flags &= ~ENEMY_ATTACK_REQUEST;
            v->action = VEHICLE_ACTION_CLEAR_AIM;
            v->point.flags &= ~VEHICLE_READY_TO_FIRE;
            v->delay = 0;
            v->point.flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
        } else {
            v->delay = v->controller->action->repeat_ticks;
        }
    }
}
