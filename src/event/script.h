#ifndef JGR_SCRIPT_H
#define JGR_SCRIPT_H

#include "camera/camera.h"
#include "textures/texture.h"

enum ScriptOpcode {
    SCRIPT_WAIT = 1,
    SCRIPT_WAIT_UNTIL = 2,

    SCRIPT_CAMERA_CREATE = 3,
    SCRIPT_CAMERA_POSITION = 4,
    SCRIPT_CAMERA_DIRECTION = 5,
    SCRIPT_CAMERA_SETTINGS = 6,
    SCRIPT_CAMERA_MOTION = 7,
    SCRIPT_CAMERA_PING_PONG = 8,
    SCRIPT_CAMERA_OFFSET = 9,
    SCRIPT_CAMERA_ROTATION = 10,
    SCRIPT_CAMERA_TO_PLAYER_VIEW = 11,

    SCRIPT_BARS_CREATE = 12,
    SCRIPT_BARS_SHOW_IN_HALF_SECOND = 13,
    SCRIPT_BARS_SHOW_IN_FRAMES = 14,
    SCRIPT_BARS_SHOW_AT_ONCE = 15,
    SCRIPT_BARS_HIDE_IN_HALF_SECOND = 16,
    SCRIPT_BARS_HIDE_IN_FRAMES = 17,
    SCRIPT_BARS_HIDE_AT_ONCE = 18,
    SCRIPT_BARS_CLEAR = 19,

    SCRIPT_MESSAGE_CREATE = 20,
    SCRIPT_MESSAGE_SHOW = 21,
    SCRIPT_MESSAGE_HIDE = 22,
    SCRIPT_MESSAGE_CLEAR = 23,

    SCRIPT_SUBTITLE_DEFAULT = 24, /* Japanese only, as SCRIPT_SUBTITLE_JP */
    SCRIPT_SUBTITLE_JP = 25,
    SCRIPT_SUBTITLE_EN = 26,
    SCRIPT_SUBTITLE_DE = 27,
    SCRIPT_SUBTITLE_FR = 28,
    SCRIPT_SUBTITLE_ES = 29,
    SCRIPT_SUBTITLE_IT = 30,
    SCRIPT_SUBTITLE_CLEAR = 31,

    SCRIPT_ACTOR_BANK = 32,
    SCRIPT_ACTOR_CREATE = 33,
    SCRIPT_ACTOR_POSITION = 34,
    SCRIPT_ACTOR_MOTION = 35,
    SCRIPT_ACTOR_PATH = 36,
    SCRIPT_ACTOR_ONCE = 37,
    SCRIPT_ACTOR_HOLD = 38,
    SCRIPT_ACTOR_LOOP = 39,
    SCRIPT_ACTOR_SEEK = 40,
    SCRIPT_ACTOR_SOUND = 41,
    SCRIPT_ACTOR_BANK_SOUND = 42,
    SCRIPT_ACTOR_ACCESSORY = 43,
    SCRIPT_ACTOR_CLEAR = 44,

    SCRIPT_MODEL_CREATE = 45,
    SCRIPT_MODEL_POSITION = 46,
    SCRIPT_MODEL_PATH = 47,
    SCRIPT_MODEL_ONCE = 48,
    SCRIPT_MODEL_MOTION = 49,
    SCRIPT_MODEL_KEYS = 50,
    SCRIPT_MODEL_LOOP = 51,
    SCRIPT_MODEL_SEEK = 52,
    SCRIPT_MODEL_SOUND = 53,
    SCRIPT_MODEL_EFFECT = 54,
    SCRIPT_MODEL_CYCLE_TEXTURES = 55,
    SCRIPT_MODEL_CLEAR = 56,

    SCRIPT_PLAYER_CREATE = 57,
    SCRIPT_PLAYER_POSITION = 58,
    SCRIPT_PLAYER_PATH = 59,
    SCRIPT_PLAYER_HOLD = 60,
    SCRIPT_PLAYER_HOLD_CLIP = 61,
    SCRIPT_PLAYER_LOOP = 62,
    SCRIPT_PLAYER_LOOP_CLIP = 63,
    SCRIPT_PLAYER_POSE = 64,
    SCRIPT_PLAYER_SHOW_EFFECT = 65,
    SCRIPT_PLAYER_HIDE_EFFECT = 66,
    SCRIPT_PLAYER_SOUND = 67,
    SCRIPT_PLAYER_ACCESSORY = 68,

    SCRIPT_PARTNER_CREATE = 69,
    SCRIPT_PARTNER_POSITION = 70,
    SCRIPT_PARTNER_PATH = 71,
    SCRIPT_PARTNER_PING_PONG = 72,
    SCRIPT_PARTNER_HOLD = 73,
    SCRIPT_PARTNER_HOLD_CLIP = 74,
    SCRIPT_PARTNER_LOOP = 75,
    SCRIPT_PARTNER_LOOP_CLIP = 76,
    SCRIPT_PARTNER_SOUND = 77,
    SCRIPT_PARTNER_ACCESSORY = 78,
    SCRIPT_PARTNER_CLEAR = 79,

    SCRIPT_VIBRATE = 80,
    SCRIPT_FADE_FROM_BLACK = 81,
    SCRIPT_FADE_TO_BLACK = 82,
    SCRIPT_CONTROL_NOP = 83,
    SCRIPT_RESTORE_CAMERA = 84,
    SCRIPT_SIGNAL_PROP = 85,
    SCRIPT_SET_TEXTURES = 86,
    SCRIPT_TEXTURE_NOP = 87,
    SCRIPT_PLAY_EFFECT = 88,
    SCRIPT_START_STAGE_MUSIC = 89,
    SCRIPT_STAGE_MUSIC_HOOK = 90,

    SCRIPT_OVERLAY_EFFECT = 91,
    SCRIPT_IMPACT_EFFECT = 92,
    SCRIPT_TRAIL = 93,
    SCRIPT_JOINT_EFFECT = 94,
    SCRIPT_ACTOR_JOINT_EFFECT = 95,
    SCRIPT_DISPLAY_CLAMP = 96,
    SCRIPT_FADE_DISPLAY_CLAMP = 97,
    SCRIPT_DISPLAY_OVERLAY = 98,
    SCRIPT_END_IF_LANGUAGE = 99,
    SCRIPT_END = 100
};

typedef union {
    int value;
    Camera *camera;
    CameraMotion *motion;
    KeyMotion *keys;
    Motion *clip;
    Model *model;
    TextureList *textures;
    TextureBinding *sets;
    char *text;
} ScriptArg;

/* one command of an event script. the opcode decides which of a, b, c and d
 * its handler reads, and as what */
typedef struct {
    int opcode;
    ScriptArg a, b, c;
    int d;
} ScriptCommand;

/* run the commands from cmd on, and return the first that stops the script.
 * SCRIPT_WAIT and SCRIPT_WAIT_UNTIL stop it, as do the ends script_end
 * returns. run_script never returns for an unknown opcode */
ScriptCommand *run_script(ScriptCommand *cmd);
void script_camera_command(ScriptCommand *cmd);
void script_letterbox_command(ScriptCommand *cmd);
void script_message_command(ScriptCommand *cmd);
void script_subtitle_command(ScriptCommand *cmd);
void script_actor_command(ScriptCommand *cmd);
void script_model_command(ScriptCommand *cmd);
void script_player_command(ScriptCommand *cmd);
void script_partner_command(ScriptCommand *cmd);
void script_vibration_command(ScriptCommand *cmd);
void script_fade_command(ScriptCommand *cmd);
void script_control_command(ScriptCommand *cmd);
void script_texture_command(ScriptCommand *cmd);
void script_audio_command(ScriptCommand *cmd);
void script_effect_command(ScriptCommand *cmd);
void script_display_command(ScriptCommand *cmd);
/* cmd must be a SCRIPT_END or a SCRIPT_END_IF_LANGUAGE. return it if it
 * ends the script, and 0 if not. a SCRIPT_END_IF_LANGUAGE for the game's
 * language ends it, and becomes SCRIPT_END in place */
ScriptCommand *script_end(ScriptCommand *cmd);

/* show text at (x, y) for frames 30 Hz frames. each subtitle is a task of
 * its own under the camera parent. each function shows it only while the
 * game's language is the one its name gives. none shows when no script task
 * ID is free. a call copies 255 bytes of text, which must all be readable. a
 * negative count keeps the subtitle until clear_subtitle, which deletes only
 * the one shown last */
/* @bug when another subtitle shows, the original leaves a persistent one on
 * screen until the camera parent ends. the port deletes it */
void show_japanese_subtitle(float x, float y, char *text, int frames);
void show_english_subtitle(float x, float y, char *text, int frames);
void show_german_subtitle(float x, float y, char *text, int frames);
void show_french_subtitle(float x, float y, char *text, int frames);
void show_spanish_subtitle(float x, float y, char *text, int frames);
void show_italian_subtitle(float x, float y, char *text, int frames);
void clear_subtitle(void);

/* create_script_message makes the script's one message task, a child of the
 * camera parent. show_script_message changes it only when lang is the game's
 * language */
void create_script_message(void);
void show_script_message(float x, float y, const char *text, int lang);
void hide_script_message(void);
void clear_script_message(void);
void script_control_noop(int value);
/* nothing sets saved_stage_cell to 0 or more, so this does nothing */
void restore_script_stage_cell(void);
void signal_script_prop(int mode, int value);
void set_script_textures(TextureBinding *textures);
void script_texture_noop(void);
/* play sample from bank. the sound's task is a child of the camera parent */
void play_script_effect(int bank, int sample);
void select_script_stage_music(void);
void script_stage_music_hook(void);

#endif
