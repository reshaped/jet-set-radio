#include "timing.h"
#include "event/demo_caption.h"
#include "sound/ambient_sound.h"
#pragma opt_loop_invariants off
#include "event/demo_sequence.h"

enum DemoCue {
    CUE_MESSAGE = 1,
    CUE_CENTER_MESSAGE = 2,
    CUE_CLEAR_MESSAGE = 3,
    CUE_CENTER_CAPTION = 4,
    CUE_CAPTION_JP = 5,
    CUE_CAPTION_EN = 6,
    CUE_CAPTION_DE = 7,
    CUE_CAPTION_FR = 8,
    CUE_CAPTION_ES = 9,
    CUE_CAPTION_IT = 10,
    CUE_NOP = 11,
    CUE_SELECT_TRACK = 12,
    CUE_PLAY_TRACK = 13,
    CUE_FADE_IN = 14,
    CUE_FADE_OUT = 15,
    CUE_END = 16
};

typedef union {
    int number;
    char *text;
} DemoArgument;

struct DemoCommand {
    int type, group, frame;
    DemoArgument a;
    int b;
    DemoArgument c;
    int duration;
};

void demo_message_command(DemoCommand *cmd);
void demo_caption_command(DemoCommand *cmd);
void demo_track_command(DemoCommand *cmd);
void demo_fade_command(DemoCommand *cmd);

void update_timeline(DemoCommand **timeline, int group, float timer)
{
    DemoCommand *cmd;

    if (!timeline) {
        return;
    }
#ifdef NONMATCHING
    if (!*timeline) {
        return;
    }
#endif
    for (cmd = *timeline; cmd->type != CUE_END; ++cmd) {
        if (cmd->group == group && cmd->frame > timer + -MOTION_STEP &&
            cmd->frame <= timer) {
            switch (cmd->type) {
            case CUE_MESSAGE:
            case CUE_CENTER_MESSAGE:
            case CUE_CLEAR_MESSAGE:
                demo_message_command(cmd);
                break;
            case CUE_CENTER_CAPTION:
            case CUE_CAPTION_JP:
            case CUE_CAPTION_EN:
            case CUE_CAPTION_DE:
            case CUE_CAPTION_FR:
            case CUE_CAPTION_ES:
            case CUE_CAPTION_IT:
                demo_caption_command(cmd);
                break;
            case CUE_NOP:
                break;
            case CUE_SELECT_TRACK:
            case CUE_PLAY_TRACK:
                demo_track_command(cmd);
                break;
            case CUE_FADE_IN:
            case CUE_FADE_OUT:
                demo_fade_command(cmd);
                break;
            case CUE_END:
                return;
            default:
#ifdef NONMATCHING
                return;
#else
                for (;;) {
                }
#endif
            }
        }
    }
}

void demo_message_command(DemoCommand *cmd)
{
    switch (cmd->type) {
    case CUE_MESSAGE:
        show_demo_message(cmd->a.number, cmd->b, cmd->c.text);
        break;
    case CUE_CENTER_MESSAGE:
        center_demo_message(cmd->a.text);
        break;
    case CUE_CLEAR_MESSAGE:
        clear_demo_message();
        break;
    }
}

void demo_caption_command(DemoCommand *cmd)
{
    switch (cmd->type) {
    case CUE_CENTER_CAPTION:
        show_centered_caption(cmd->a.text, cmd->b, cmd->c.number);
        break;
    case CUE_CAPTION_JP:
        show_japanese_caption(cmd->a.number, cmd->b, cmd->c.text,
                              cmd->duration);
        break;
    case CUE_CAPTION_EN:
        show_english_caption(cmd->a.number, cmd->b, cmd->c.text, cmd->duration);
        break;
    case CUE_CAPTION_DE:
        show_german_caption(cmd->a.number, cmd->b, cmd->c.text, cmd->duration);
        break;
    case CUE_CAPTION_FR:
        show_french_caption(cmd->a.number, cmd->b, cmd->c.text, cmd->duration);
        break;
    case CUE_CAPTION_ES:
        show_spanish_caption(cmd->a.number, cmd->b, cmd->c.text, cmd->duration);
        break;
    case CUE_CAPTION_IT:
        show_italian_caption(cmd->a.number, cmd->b, cmd->c.text, cmd->duration);
        break;
    }
}

void demo_track_command(DemoCommand *cmd)
{
    switch (cmd->type) {
    case CUE_SELECT_TRACK:
        get_demo_sequence(cmd->a.number);
        break;
    case CUE_PLAY_TRACK:
        play_caption_track(cmd->a.number);
        break;
    }
}

void demo_fade_command(DemoCommand *cmd)
{
    switch (cmd->type) {
    case CUE_FADE_IN:
        fade_in_demo();
        break;
    case CUE_FADE_OUT:
        fade_out_demo();
        break;
    }
}
