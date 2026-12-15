#include "draw/fade.h"
#include "event/script_actor.h"
#include "event/script_model.h"
#include "event/script_player.h"
#include "event/script_partner.h"
#include "event/script_effects.h"
#include "event/script_trail.h"
#include "event/letterbox.h"
#include "event/script.h"
#include "game.h"
#include "motion/motion.h"
#include "textures/lists.h"

ScriptCommand *run_script(ScriptCommand *cmd)
{
    for (;;) {
        switch (cmd->opcode) {
        case SCRIPT_WAIT:
        case SCRIPT_WAIT_UNTIL:
            return cmd;
        case SCRIPT_CAMERA_CREATE:
        case SCRIPT_CAMERA_POSITION:
        case SCRIPT_CAMERA_DIRECTION:
        case SCRIPT_CAMERA_SETTINGS:
        case SCRIPT_CAMERA_MOTION:
        case SCRIPT_CAMERA_PING_PONG:
        case SCRIPT_CAMERA_OFFSET:
        case SCRIPT_CAMERA_ROTATION:
        case SCRIPT_CAMERA_TO_PLAYER_VIEW:
            script_camera_command(cmd);
            break;
        case SCRIPT_BARS_CREATE:
        case SCRIPT_BARS_SHOW_IN_HALF_SECOND:
        case SCRIPT_BARS_SHOW_IN_FRAMES:
        case SCRIPT_BARS_SHOW_AT_ONCE:
        case SCRIPT_BARS_HIDE_IN_HALF_SECOND:
        case SCRIPT_BARS_HIDE_IN_FRAMES:
        case SCRIPT_BARS_HIDE_AT_ONCE:
        case SCRIPT_BARS_CLEAR:
            script_letterbox_command(cmd);
            break;
        case SCRIPT_MESSAGE_CREATE:
        case SCRIPT_MESSAGE_SHOW:
        case SCRIPT_MESSAGE_HIDE:
        case SCRIPT_MESSAGE_CLEAR:
            script_message_command(cmd);
            break;
        case SCRIPT_SUBTITLE_DEFAULT:
        case SCRIPT_SUBTITLE_JP:
        case SCRIPT_SUBTITLE_EN:
        case SCRIPT_SUBTITLE_DE:
        case SCRIPT_SUBTITLE_FR:
        case SCRIPT_SUBTITLE_ES:
        case SCRIPT_SUBTITLE_IT:
        case SCRIPT_SUBTITLE_CLEAR:
            script_subtitle_command(cmd);
            break;
        case SCRIPT_ACTOR_BANK:
        case SCRIPT_ACTOR_CREATE:
        case SCRIPT_ACTOR_POSITION:
        case SCRIPT_ACTOR_MOTION:
        case SCRIPT_ACTOR_PATH:
        case SCRIPT_ACTOR_ONCE:
        case SCRIPT_ACTOR_HOLD:
        case SCRIPT_ACTOR_LOOP:
        case SCRIPT_ACTOR_SEEK:
        case SCRIPT_ACTOR_SOUND:
        case SCRIPT_ACTOR_BANK_SOUND:
        case SCRIPT_ACTOR_ACCESSORY:
        case SCRIPT_ACTOR_CLEAR:
            script_actor_command(cmd);
            break;
        case SCRIPT_MODEL_CREATE:
        case SCRIPT_MODEL_POSITION:
        case SCRIPT_MODEL_PATH:
        case SCRIPT_MODEL_ONCE:
        case SCRIPT_MODEL_MOTION:
        case SCRIPT_MODEL_KEYS:
        case SCRIPT_MODEL_LOOP:
        case SCRIPT_MODEL_SEEK:
        case SCRIPT_MODEL_SOUND:
        case SCRIPT_MODEL_EFFECT:
        case SCRIPT_MODEL_CYCLE_TEXTURES:
        case SCRIPT_MODEL_CLEAR:
            script_model_command(cmd);
            break;
        case SCRIPT_PLAYER_CREATE:
        case SCRIPT_PLAYER_POSITION:
        case SCRIPT_PLAYER_PATH:
        case SCRIPT_PLAYER_HOLD:
        case SCRIPT_PLAYER_HOLD_CLIP:
        case SCRIPT_PLAYER_LOOP:
        case SCRIPT_PLAYER_LOOP_CLIP:
        case SCRIPT_PLAYER_POSE:
        case SCRIPT_PLAYER_SHOW_EFFECT:
        case SCRIPT_PLAYER_HIDE_EFFECT:
        case SCRIPT_PLAYER_SOUND:
        case SCRIPT_PLAYER_ACCESSORY:
            script_player_command(cmd);
            break;
        case SCRIPT_PARTNER_CREATE:
        case SCRIPT_PARTNER_POSITION:
        case SCRIPT_PARTNER_PATH:
        case SCRIPT_PARTNER_PING_PONG:
        case SCRIPT_PARTNER_HOLD:
        case SCRIPT_PARTNER_HOLD_CLIP:
        case SCRIPT_PARTNER_LOOP:
        case SCRIPT_PARTNER_LOOP_CLIP:
        case SCRIPT_PARTNER_SOUND:
        case SCRIPT_PARTNER_ACCESSORY:
        case SCRIPT_PARTNER_CLEAR:
            script_partner_command(cmd);
            break;
        case SCRIPT_VIBRATE:
            script_vibration_command(cmd);
            break;
        case SCRIPT_FADE_FROM_BLACK:
        case SCRIPT_FADE_TO_BLACK:
            script_fade_command(cmd);
            break;
        case SCRIPT_CONTROL_NOP:
        case SCRIPT_RESTORE_CAMERA:
        case SCRIPT_SIGNAL_PROP:
            script_control_command(cmd);
            break;
        case SCRIPT_SET_TEXTURES:
        case SCRIPT_TEXTURE_NOP:
            script_texture_command(cmd);
            break;
        case SCRIPT_PLAY_EFFECT:
        case SCRIPT_START_STAGE_MUSIC:
        case SCRIPT_STAGE_MUSIC_HOOK:
            script_audio_command(cmd);
            break;
        case SCRIPT_OVERLAY_EFFECT:
        case SCRIPT_IMPACT_EFFECT:
        case SCRIPT_TRAIL:
        case SCRIPT_JOINT_EFFECT:
        case SCRIPT_ACTOR_JOINT_EFFECT:
            script_effect_command(cmd);
            break;
        case SCRIPT_DISPLAY_CLAMP:
        case SCRIPT_FADE_DISPLAY_CLAMP:
        case SCRIPT_DISPLAY_OVERLAY:
            script_display_command(cmd);
            break;
        case SCRIPT_END_IF_LANGUAGE:
        case SCRIPT_END: {
            ScriptCommand *stop = script_end(cmd);
            if (stop) {
                return stop;
            }
            break;
        }
        default:
            for (;;) {
            }
        }
        ++cmd;
    }
}

void script_camera_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_CAMERA_CREATE:
        ensure_camera();
        break;
    case SCRIPT_CAMERA_POSITION:
        request_camera_position(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_CAMERA_DIRECTION:
        request_camera_direction(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_CAMERA_SETTINGS:
        request_camera_settings(cmd->a.camera);
        break;
    case SCRIPT_CAMERA_MOTION:
        request_camera_motion(cmd->a.camera, cmd->b.motion);
        break;
    case SCRIPT_CAMERA_PING_PONG:
        request_camera_ping_pong(cmd->a.camera, cmd->b.motion);
        break;
    case SCRIPT_CAMERA_OFFSET:
        request_camera_offset(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_CAMERA_ROTATION:
        request_camera_rotation(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_CAMERA_TO_PLAYER_VIEW:
        request_camera_to_player_view();
        break;
    }
}

void script_letterbox_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_BARS_CREATE:
        create_script_bars();
        break;
    case SCRIPT_BARS_SHOW_IN_HALF_SECOND:
        show_bars_in_half_second();
        break;
    case SCRIPT_BARS_SHOW_IN_FRAMES:
        show_bars_in_frames(cmd->a.value);
        break;
    case SCRIPT_BARS_SHOW_AT_ONCE:
        show_bars_at_once();
        break;
    case SCRIPT_BARS_HIDE_IN_HALF_SECOND:
        hide_bars_in_half_second();
        break;
    case SCRIPT_BARS_HIDE_IN_FRAMES:
        hide_bars_in_frames(cmd->a.value);
        break;
    case SCRIPT_BARS_HIDE_AT_ONCE:
        hide_bars_at_once();
        break;
    case SCRIPT_BARS_CLEAR:
        clear_script_bars();
        break;
    }
}

void script_message_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_MESSAGE_CREATE:
        create_script_message();
        break;
    case SCRIPT_MESSAGE_SHOW:
        show_script_message(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_MESSAGE_HIDE:
        hide_script_message();
        break;
    case SCRIPT_MESSAGE_CLEAR:
        clear_script_message();
        break;
    }
}

void script_subtitle_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_SUBTITLE_DEFAULT:
        show_japanese_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_JP:
        show_japanese_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_EN:
        show_english_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_DE:
        show_german_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_FR:
        show_french_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_ES:
        show_spanish_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_IT:
        show_italian_subtitle(cmd->a.value, cmd->b.value, cmd->c.text, cmd->d);
        break;
    case SCRIPT_SUBTITLE_CLEAR:
        clear_subtitle();
        break;
    }
}

void script_actor_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_ACTOR_BANK:
        request_script_bank(cmd->a.value);
        break;
    case SCRIPT_ACTOR_CREATE:
        create_script_actor(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_ACTOR_POSITION:
        position_script_actor(cmd->a.value, cmd->b.value, cmd->c.value, cmd->d);
        break;
    case SCRIPT_ACTOR_MOTION:
        set_script_actor_motion(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_ACTOR_PATH:
        set_script_actor_path(cmd->a.value, cmd->b.keys);
        break;
    case SCRIPT_ACTOR_ONCE:
        play_script_actor_once(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_ACTOR_HOLD:
        hold_script_actor_motion(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_ACTOR_LOOP:
        loop_script_actor_motion(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_ACTOR_SEEK:
        seek_script_actor_motion(cmd->a.value, cmd->b.clip, cmd->c.value);
        break;
    case SCRIPT_ACTOR_SOUND:
        play_script_actor_sound(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_ACTOR_BANK_SOUND:
        play_script_actor_bank_sound(cmd->a.value, cmd->b.value, cmd->c.value,
                                     cmd->d);
        break;
    case SCRIPT_ACTOR_ACCESSORY:
        set_script_actor_accessory(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_ACTOR_CLEAR:
        clear_script_actor(cmd->a.value);
        break;
    }
}

void script_model_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_MODEL_CREATE:
        create_script_model(cmd->a.value, cmd->b.model, cmd->c.textures,
                            cmd->d);
        break;
    case SCRIPT_MODEL_POSITION:
        position_script_model(cmd->a.value, cmd->b.value, cmd->c.value, cmd->d);
        break;
    case SCRIPT_MODEL_PATH:
        set_script_model_path(cmd->a.value, cmd->b.keys, cmd->c.value);
        break;
    case SCRIPT_MODEL_ONCE:
        play_script_model_once(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_MODEL_MOTION:
        set_script_model_motion(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_MODEL_KEYS:
        set_script_model_keys(cmd->a.value, cmd->b.keys);
        break;
    case SCRIPT_MODEL_LOOP:
        loop_script_model_motion(cmd->a.value, cmd->b.clip);
        break;
    case SCRIPT_MODEL_SEEK:
        seek_script_model_motion(cmd->a.value, cmd->b.clip, cmd->c.value);
        break;
    case SCRIPT_MODEL_SOUND:
        play_script_model_sound(cmd->a.value, cmd->b.value, cmd->c.value,
                                cmd->d);
        break;
    case SCRIPT_MODEL_EFFECT:
        play_script_model_effect(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_MODEL_CYCLE_TEXTURES:
        cycle_script_model_textures(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_MODEL_CLEAR:
        clear_script_model(cmd->a.value);
        break;
    }
}

void script_player_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_PLAYER_CREATE:
        create_script_player();
        break;
    case SCRIPT_PLAYER_POSITION:
        position_script_player(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PLAYER_PATH:
        set_script_player_path(cmd->a.keys);
        break;
    case SCRIPT_PLAYER_HOLD:
        hold_script_player(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PLAYER_HOLD_CLIP:
        hold_script_player_clip(cmd->a.clip, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PLAYER_LOOP:
        loop_script_player(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PLAYER_LOOP_CLIP:
        loop_script_player_clip(cmd->a.clip, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PLAYER_POSE:
        request_script_player_pose();
        break;
    case SCRIPT_PLAYER_SHOW_EFFECT:
        show_script_player_effect();
        break;
    case SCRIPT_PLAYER_HIDE_EFFECT:
        hide_script_player_effect();
        break;
    case SCRIPT_PLAYER_SOUND:
        play_script_player_sound(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PLAYER_ACCESSORY:
        change_player_accessory(cmd->a.value);
        break;
    }
}

void script_partner_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_PARTNER_CREATE:
        create_script_partner();
        break;
    case SCRIPT_PARTNER_POSITION:
        position_script_partner(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PARTNER_PATH:
        set_script_partner_path(cmd->a.keys);
        break;
    case SCRIPT_PARTNER_PING_PONG:
        set_script_partner_ping_pong_path(cmd->a.keys);
        break;
    case SCRIPT_PARTNER_HOLD:
        hold_script_partner(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PARTNER_HOLD_CLIP:
        hold_script_partner_clip(cmd->a.clip, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PARTNER_LOOP:
        loop_script_partner(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PARTNER_LOOP_CLIP:
        loop_script_partner_clip(cmd->a.clip, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_PARTNER_SOUND:
        play_script_partner_sound(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_PARTNER_ACCESSORY:
        change_partner_accessory(cmd->a.value);
        break;
    case SCRIPT_PARTNER_CLEAR:
        clear_script_partner();
        break;
    }
}

void script_vibration_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_VIBRATE:
        script_vibration(cmd->a.value);
        break;
    }
}

void script_control_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_CONTROL_NOP:
        script_control_noop(cmd->a.value);
        break;
    case SCRIPT_RESTORE_CAMERA:
        restore_script_stage_cell();
        break;
    case SCRIPT_SIGNAL_PROP:
        signal_script_prop(cmd->a.value, cmd->b.value);
        break;
    }
}

void script_texture_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_SET_TEXTURES:
        set_script_textures(cmd->a.sets);
        break;
    case SCRIPT_TEXTURE_NOP:
        script_texture_noop();
        break;
    }
}

void script_audio_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_PLAY_EFFECT:
        play_script_effect(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_START_STAGE_MUSIC:
        select_script_stage_music();
        break;
    case SCRIPT_STAGE_MUSIC_HOOK:
        script_stage_music_hook();
        break;
    }
}

void script_effect_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_OVERLAY_EFFECT:
        create_script_overlay_effect(cmd->a.value, cmd->b.value, cmd->c.value);
        break;
    case SCRIPT_IMPACT_EFFECT:
        create_script_impact_effect(cmd->a.value, cmd->b.value, cmd->c.value,
                                    cmd->d);
        break;
    case SCRIPT_JOINT_EFFECT:
        create_joint_effect_at(cmd->a.value, cmd->b.value, cmd->c.value,
                               cmd->d);
        break;
    case SCRIPT_ACTOR_JOINT_EFFECT:
        create_actor_joint_effect(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_TRAIL:
        create_script_trail(cmd->a.keys, cmd->b.keys);
        break;
    }
}

void script_display_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_DISPLAY_CLAMP:
        script_set_display_clamp(cmd->a.value, cmd->b.value);
        break;
    case SCRIPT_FADE_DISPLAY_CLAMP:
        script_fade_display_clamp(cmd->a.value);
        break;
    case SCRIPT_DISPLAY_OVERLAY:
        script_set_display_overlay(cmd->a.value);
        break;
    }
}

void script_fade_command(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_FADE_FROM_BLACK:
        script_fade_from_black();
        break;
    case SCRIPT_FADE_TO_BLACK:
        script_fade_to_black();
        break;
    }
}

ScriptCommand *script_end(ScriptCommand *cmd)
{
    switch (cmd->opcode) {
    case SCRIPT_END:
        return cmd;
    case SCRIPT_END_IF_LANGUAGE:
        if (cmd->a.value == language) {
            cmd->opcode = SCRIPT_END;
            return cmd;
        }
        return 0;
    }
#ifdef NONMATCHING
    return 0;
#endif
}
