#include "player/player.h"
#include "enemy/enemy_tracking.h"
#include "ninja_memory.h"
#include "enemy/squad/squad_member.h"
#include "sound/playback.h"
#include "stages/group.h"

void squad_member_start(SquadMember *member)
{
    member->state = STANCE_WAIT;
    member->substate = OVERLAY_SELECT;
    member->overlay = STANCE_ANIM_NO_OVERLAY;
    member->point.position = member->next_position = member->point.goal;
    njMemCopy(&member->point.rotation, &member->group->owner->rotation,
              sizeof(Angles));
    member->previous_yaw = member->point.rotation.y;
}

void squad_member_wait_for_activation(SquadMember *member)
{
    if (!(member->point.flags & ENEMY_WAIT_PATH)) {
        member->point.flags &= ~ENEMY_HIDDEN;
        member->state = STANCE_POLL;
    }
}

void squad_member_poll_flags(SquadMember *member)
{
    member->point.flags &= ~STANCE_LOWER_REQUEST;
    if (member->point.flags & ENEMY_STOP_REQUEST) {
        member->state = STANCE_RAISE;
    } else if (member->point.flags & STANCE_RAISE_REQUEST) {
        member->state = STANCE_RAISE;
    } else if (member->point.flags & STANCE_RESET_REQUEST) {
        member->state = STANCE_RESET;
    } else if (member->point.flags & STANCE_TURN_REQUEST) {
        member->state = STANCE_RAISE;
    }
}

void squad_member_aim(SquadMember *member)
{
    EnemyTask *owner;
    member->point.flags &= ~STANCE_RAISE_REQUEST;
    if (member->point.flags & ENEMY_STOP_REQUEST) {
        member->state = STANCE_STOP;
    } else if (member->point.flags & STANCE_LOWER_REQUEST) {
        member->state = STANCE_LOWER;
    } else if (member->point.flags & STANCE_TURN_REQUEST) {
        member->state = STANCE_ENTER_TURN;
    }
    owner = member->group->owner;
    if (owner->flags & FORMATION_PLAYER_IN_RANGE) {
        aim_squad_member(member, &owner->player->position);
    }
}

void squad_member_turn(SquadMember *member)
{
    member->point.flags &= ~STANCE_TURN_REQUEST;
    if (member->point.flags & (STANCE_LOWER_REQUEST | STANCE_RAISE_REQUEST)) {
        member->state = STANCE_EXIT_TURN;
    } else if (member->point.flags & ENEMY_TARGET_COMPLETE) {
        member->animation = STANCE_ANIM_TURN_HOLD;
    } else if (turn_squad_member(member)) {
        member->animation = STANCE_ANIM_TURN_A;
    } else {
        member->animation = STANCE_ANIM_TURN_B;
    }
}

void squad_member_reset(SquadMember *member)
{
    member->state = STANCE_WAIT_FOR_RESET;
    member->animation = STANCE_ANIM_RESET;
}

void squad_member_wait_for_reset(SquadMember *member)
{
    if (member->animation != STANCE_ANIM_RESET) {
        member->point.flags &= ~STANCE_RESET_REQUEST;
        member->state = STANCE_POLL;
        njMemCopy(&member->target_rotation, &member->point.rotation,
                  sizeof(Angles));
    }
}

void squad_member_stop(SquadMember *member)
{
    if (member->animation == STANCE_ANIM_AIM) {
        member->animation = STANCE_ANIM_STOP;
    }
}

void squad_member_enter_turn(SquadMember *member)
{
    if (member->animation == STANCE_ANIM_AIM) {
        member->animation = STANCE_ANIM_READY;
    } else if (member->animation == STANCE_ANIM_READY &&
               !(member->group->owner->flags & ENEMY_AIRBORNE)) {
        member->animation = STANCE_ANIM_TURN_ENTER;
        member->state = STANCE_WAIT_FOR_TURN;
    }
}

void squad_member_wait_for_turn(SquadMember *member)
{
    if (member->animation != STANCE_ANIM_TURN_ENTER) {
        member->state = STANCE_TURN;
    }
}

#pragma opt_common_subs off
void squad_member_exit_turn(SquadMember *member)
{
    if (member->animation == STANCE_ANIM_TURN_A ||
        member->animation == STANCE_ANIM_TURN_B) {
        member->animation = STANCE_ANIM_TURN_EXIT;
        member->state = STANCE_WAIT_FOR_IDLE;
    }
}

#pragma opt_common_subs on
void squad_member_wait_for_idle(SquadMember *member)
{
    if (member->animation != STANCE_ANIM_TURN_EXIT) {
        member->animation = STANCE_ANIM_IDLE;
        member->state = STANCE_POLL;
    }
}

void squad_member_lower(SquadMember *member)
{
    if (member->animation == STANCE_ANIM_AIM) {
        member->animation = STANCE_ANIM_LOWER;
        member->state = STANCE_WAIT_FOR_LOWER;
    }
}

void squad_member_wait_for_lower(SquadMember *member)
{
    if (member->animation != STANCE_ANIM_LOWER) {
        member->state = STANCE_POLL;
    }
}

void squad_member_raise(SquadMember *member)
{
    if (member->animation == STANCE_ANIM_IDLE) {
        member->animation = STANCE_ANIM_RAISE;
        member->state = STANCE_WAIT_FOR_RAISE;
    }
}

void squad_member_wait_for_raise(SquadMember *member)
{
    if (member->animation != STANCE_ANIM_RAISE) {
        member->state = STANCE_AIM;
    }
}

void squad_member_select_overlay(SquadMember *member)
{
    if (member->point.flags & FORMATION_SIGNAL) {
        member->substate = OVERLAY_WAIT_FOR_CLEAR;
    } else if (member->point.flags & ENEMY_ATTACK_REQUEST) {
        if (member->animation == STANCE_ANIM_AIM) {
            member->substate = OVERLAY_START_BASE;
        } else if (member->animation == STANCE_ANIM_IDLE) {
            member->substate = OVERLAY_START_LAYER;
        }
    }
}

void squad_member_wait_for_clear(SquadMember *member)
{
    if (!(member->group->owner->flags & FORMATION_SIGNAL)) {
        member->point.flags &= ~FORMATION_SIGNAL;
        member->substate = OVERLAY_SELECT;
    }
}

void squad_member_start_base_action(SquadMember *member)
{
    member->substate = OVERLAY_RUN_BASE;
    member->overlay = STANCE_ANIM_BASE_START;
    begin_squad_action(member);
}

#pragma opt_common_subs off
void squad_member_run_base_action(SquadMember *member)
{
    enemy_marker_requested = 1;
    advance_member_action(member);
    if (!(member->point.flags & ENEMY_ATTACK_REQUEST)) {
        member->substate = OVERLAY_FINISH_BASE;
        member->overlay = STANCE_ANIM_BASE_FINISH;
    }
}

void squad_member_finish_base_action(SquadMember *member)
{
    if (member->sound) {
        delete_task(&member->sound->task);
        member->sound = 0;
    }
    if (member->overlay != STANCE_ANIM_BASE_FINISH) {
        member->substate = OVERLAY_SELECT;
        member->overlay = STANCE_ANIM_NO_OVERLAY;
    }
}

void squad_member_start_layer_action(SquadMember *member)
{
    member->substate = OVERLAY_RUN_LAYER;
    member->overlay = STANCE_ANIM_LAYER_START;
    begin_squad_action(member);
}

void squad_member_run_layer_action(SquadMember *member)
{
    enemy_marker_requested = 1;
    advance_member_action(member);
    if (!(member->point.flags & ENEMY_ATTACK_REQUEST)) {
        member->substate = OVERLAY_FINISH_LAYER;
        member->overlay = STANCE_ANIM_LAYER_FINISH;
    }
}

void squad_member_finish_layer_action(SquadMember *member)
{
    if (member->sound) {
        delete_task(&member->sound->task);
        member->sound = 0;
    }
    if (member->overlay != STANCE_ANIM_LAYER_FINISH) {
        member->substate = OVERLAY_SELECT;
        member->overlay = STANCE_ANIM_NO_OVERLAY;
    }
}
