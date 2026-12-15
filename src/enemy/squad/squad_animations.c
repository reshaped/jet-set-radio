#pragma opt_common_subs off
#include "enemy/enemy_resources.h"
#include "runtime.h"
#include "enemy/squad/squad_member.h"
#include "sound/playback.h"

void squad_motion_ready(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[0];
        member->part_motion = rocket_part_motions[0];
        member->frame = 0.0F;
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_CLAMP);
    }
}

/* an idle member starts STANCE_ANIM_IDLE_OVERLAY with this chance a tick */
#define FIDGET_CHANCE 0.001F

void squad_motion_idle(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[1];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
        if (rand() / RAND_RANGE < FIDGET_CHANCE) {
            member->animation = STANCE_ANIM_IDLE_OVERLAY;
        }
    }
}

void squad_motion_idle_overlay(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[1];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_IDLE;
        }
    }
}

void squad_motion_turn_exit(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[3];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[2];
        member->part_frame = 0.0F;
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_IDLE;
        }
        if (member->part_motion->frames - 1 <= member->part_frame) {
            member->part_motion = rocket_part_motions[0];
        }
    }
}

void squad_motion_turn_enter(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[5];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[1];
        member->part_frame = 0.0F;
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_TURN_A;
        }
        if (member->part_motion &&
            member->part_frame >= member->part_motion->frames - 1) {
            member->part_motion = 0;
        }
    }
}

void squad_motion_raise(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[12];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_AIM;
        }
    }
}

/* squad_motion_raise's clip, played backward from its last frame */
void squad_motion_lower(SquadMember *member)
{
    const float speed = -1.0F;
    if (!member->animation_started) {
        member->motion = rocket_motions[12];
        member->frame = member->motion->frames + speed;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, speed,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_IDLE;
        }
    }
}

void squad_motion_reset(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[13];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->animation = STANCE_ANIM_IDLE;
        }
    }
}

void squad_motion_stop(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[14];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_CLAMP);
    }
}

void squad_motion_aim(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[15];
        member->frame = 0.0F;
        member->part_motion = rocket_part_motions[0];
        member->additive_motion = rocket_motions[19];
        member->additive_frame = 0.0F;
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
    }
}

void squad_motion_turn_a(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[16];
        member->frame = 0.0F;
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
    }
}

void squad_motion_turn_b(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[18];
        member->frame = 0.0F;
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
    }
}

void squad_motion_turn_hold(SquadMember *member)
{
    if (!member->animation_started) {
        member->motion = rocket_motions[20];
        member->frame = 0.0F;
        ++member->animation_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
    }
}

void squad_motion_base_overlay_start(SquadMember *member)
{
    if (!member->overlay_started) {
        member->motion = rocket_motions[6];
        member->frame = 0.0F;
        ++member->overlay_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_CLAMP);
    }
}

void squad_motion_base_overlay_loop(SquadMember *member)
{
    if (!member->overlay_started) {
        member->motion = rocket_motions[7];
        member->frame = 0.0F;
        ++member->overlay_started;
    } else {
        advance_motion(member->motion, &member->frame, 1.0F, MOTION_LOOP);
        if (member->effect_motion &&
            advance_motion(member->effect_motion, &member->effect_frame, 1.0F,
                           MOTION_CLAMP)) {
            member->effect_motion = 0;
            if (member->sound) {
                delete_task(&member->sound->task);
                member->sound = 0;
            }
        }
    }
}

void squad_motion_base_overlay_finish(SquadMember *member)
{
    if (!member->overlay_started) {
        member->motion = rocket_motions[8];
        member->frame = 0.0F;
        member->effect_motion = 0;
        ++member->overlay_started;
    } else {
        if (advance_motion(member->motion, &member->frame, 1.0F,
                           MOTION_CLAMP)) {
            member->overlay = STANCE_ANIM_AIM;
        }
    }
}

void squad_motion_layer_overlay_start(SquadMember *member)
{
    if (!member->overlay_started) {
        member->overlay_motion = rocket_motions[9];
        member->overlay_frame = 0.0F;
        ++member->overlay_started;
    } else {
        advance_motion(member->overlay_motion, &member->overlay_frame, 1.0F,
                       MOTION_CLAMP);
    }
}

void squad_motion_layer_overlay_loop(SquadMember *member)
{
    if (!member->overlay_started) {
        member->overlay_motion = rocket_motions[10];
        member->overlay_frame = 0.0F;
        ++member->overlay_started;
    } else {
        advance_motion(member->overlay_motion, &member->overlay_frame, 1.0F,
                       MOTION_LOOP);
        if (member->effect_motion &&
            advance_motion(member->effect_motion, &member->effect_frame, 1.0F,
                           MOTION_CLAMP)) {
            member->effect_motion = 0;
            if (member->sound) {
                delete_task(&member->sound->task);
                member->sound = 0;
            }
        }
    }
}

void squad_motion_layer_overlay_finish(SquadMember *member)
{
    if (!member->overlay_started) {
        member->overlay_motion = rocket_motions[11];
        member->overlay_frame = 0.0F;
        member->effect_motion = 0;
        ++member->overlay_started;
    } else {
        if (advance_motion(member->overlay_motion, &member->overlay_frame, 1.0F,
                           MOTION_CLAMP)) {
            member->overlay = STANCE_ANIM_IDLE;
            member->overlay_motion = 0;
        }
    }
}
