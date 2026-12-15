#include "timing.h"
#include "vmu/vibration.h"
#include "runtime.h"
#include "textures/interface.h"
#include "game.h"
#include "object/area_message.h"
#include "sound/stream.h"
#include "draw/sprite_quad.h"
#include "text/text.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

/* nothing enters MESSAGE_BLANK or MESSAGE_HIDDEN */
enum MessageStep {
    MESSAGE_RESET,
    MESSAGE_IDLE,
    MESSAGE_BLANK,
    MESSAGE_ALERT,
    MESSAGE_WAIT_VOICE,
    MESSAGE_SHOW,
    MESSAGE_SCROLL,
    MESSAGE_HOLD,
    MESSAGE_HIDDEN
};

#define MESSAGE_REPEAT 2
#define MESSAGE_WIDTH 256
#define MESSAGE_LIMIT 256.0F
#define MESSAGE_RIGHT 252
#define MESSAGE_MARGIN 4
#define MESSAGE_SPEED 6
#define MESSAGE_X 192
#define MESSAGE_Y 415
#define MESSAGE_HOLD_TICKS 60
#define ALERT_PERIOD 15
#define ALERT_LIT_TICKS 8

#define MESSAGE(task) ((AreaMessage *)(task))
#define MESSAGE_VIBRATION 21

#pragma opt_common_subs off
void set_area_message(Task *task, int track, const char *text)
{
    if (task) {
        start_vibration(MESSAGE_VIBRATION, 1.0F);
#ifdef NONMATCHING
        if (text) {
            unsigned i;
            for (i = 0; i < sizeof(MESSAGE(task)->text) - 1 && text[i]; ++i) {
                MESSAGE(task)->text[i] = text[i];
            }
            MESSAGE(task)->text[i] = 0;
        } else {
            MESSAGE(task)->text[0] = 0;
        }
        MESSAGE(task)->flags &= ~MESSAGE_REPEAT;
        MESSAGE(task)->alert_ticks = 0;
        MESSAGE(task)->hold_ticks = 0;
#else
        /* the original copies text alone. the repeat flag and both tick
         * counts keep their values */
        __strcpy(MESSAGE(task)->text, text);
#endif
        MESSAGE(task)->track = track;
        MESSAGE(task)->text_x = MESSAGE(task)->x + MESSAGE_WIDTH;
        MESSAGE(task)->text_y = MESSAGE(task)->y + MESSAGE_MARGIN;
        MESSAGE(task)->width = full_text_width(MESSAGE(task)->text, 1);
        MESSAGE(task)->state = MESSAGE_ALERT;
        set_text_font(0);
    }
}

#pragma opt_common_subs reset
void area_message(Task *task, int track, const char *text, int lang)
{
    if (lang == language) {
        set_area_message(task, track, text);
    }
}

void hold_area_message(Task *task, int track, const char *text, int lang)
{
    if (lang == language && task) {
        set_area_message(task, track, text);
        MESSAGE(task)->flags |= MESSAGE_REPEAT;
    }
}

void clear_area_message(Task *task)
{
    if (task) {
        MESSAGE(task)->flags &= ~MESSAGE_REPEAT;
        MESSAGE(task)->state = MESSAGE_RESET;
    }
}

void init_area_message(Task *task)
{
    MESSAGE(task)->state = MESSAGE_RESET;
    MESSAGE(task)->flags = 0;
    MESSAGE(task)->x = MESSAGE_X;
    MESSAGE(task)->y = MESSAGE_Y;
    MESSAGE(task)->hold_ticks = 0;
    MESSAGE(task)->alert_ticks = 0;
    MESSAGE(task)->text_x = MESSAGE(task)->x + MESSAGE_MARGIN;
    MESSAGE(task)->text_y = MESSAGE(task)->y + MESSAGE_MARGIN;
    MESSAGE(task)->visible = 1;
    position_sprites(area_message_frame_a, 0, 0, -0.15F);
    position_sprites(area_message_panel, 0, 0, -0.20F);
    position_sprites(area_message_border, 0, 0, -0.18F);
    position_sprites(area_message_alert, 0, 0, -0.19F);
    position_sprites(area_message_border_alt, 0, 0, -0.18F);
    position_sprites(area_message_alert_alt, 0, 0, -0.19F);
}

void update_area_message(Task *task)
{
    switch (MESSAGE(task)->state) {
    case MESSAGE_RESET:
        MESSAGE(task)->state = MESSAGE_IDLE;
        break;
    case MESSAGE_IDLE:
    case MESSAGE_BLANK:
        break;
    case MESSAGE_ALERT:
        MESSAGE(task)->state = MESSAGE_WAIT_VOICE;
        break;
    case MESSAGE_WAIT_VOICE:
        if (++MESSAGE(task)->alert_ticks > GAME_TICKS_PER_SECOND) {
            select_localized_stream_track(MESSAGE(task)->track);
            MESSAGE(task)->alert_ticks = 0;
            MESSAGE(task)->state = MESSAGE_SHOW;
        }
        break;
    case MESSAGE_SHOW:
        MESSAGE(task)->state = MESSAGE_SCROLL;
        break;
    case MESSAGE_SCROLL:
        if ((MESSAGE(task)->flags & MESSAGE_REPEAT) >> 1) {
            MESSAGE(task)->text_x -= MESSAGE_SPEED;
            if (MESSAGE(task)->text_x + MESSAGE(task)->width <
                MESSAGE(task)->x + -MESSAGE_MARGIN) {
                MESSAGE(task)->text_x = MESSAGE(task)->x + MESSAGE_WIDTH;
            }
        } else {
            MESSAGE(task)->text_x -= MESSAGE_SPEED;
            if (MESSAGE(task)->width > MESSAGE_LIMIT) {
                if (MESSAGE(task)->text_x + MESSAGE(task)->width <
                    MESSAGE(task)->x + MESSAGE_RIGHT) {
                    MESSAGE(task)->text_x =
                        MESSAGE(task)->x + MESSAGE_RIGHT - MESSAGE(task)->width;
                    MESSAGE(task)->state = MESSAGE_HOLD;
                }
            } else if (MESSAGE(task)->text_x <
                       MESSAGE(task)->x + MESSAGE_MARGIN) {
                MESSAGE(task)->text_x = MESSAGE(task)->x + MESSAGE_MARGIN;
                MESSAGE(task)->state = MESSAGE_HOLD;
            }
        }
        break;
    case MESSAGE_HOLD:
        if (++MESSAGE(task)->hold_ticks >= MESSAGE_HOLD_TICKS) {
            MESSAGE(task)->hold_ticks = 0;
            MESSAGE(task)->state = MESSAGE_IDLE;
        }
        break;
    case MESSAGE_HIDDEN:
        break;
    }
}

void draw_area_message(Task *task)
{
    SpritePoint clip[2];
    if (MESSAGE(task)->visible) {
        switch (MESSAGE(task)->state) {
        case MESSAGE_ALERT:
            break;
        case MESSAGE_WAIT_VOICE:
            if (MESSAGE(task)->alert_ticks % ALERT_PERIOD < ALERT_LIT_TICKS) {
                draw_sprites(&game_01_set_000, area_message_alert);
            }
            draw_sprites(&game_01_set_000, area_message_border);
            break;
        case MESSAGE_SHOW:
        case MESSAGE_SCROLL:
        case MESSAGE_HOLD:
            draw_sprites(&game_01_set_000, area_message_panel);
            draw_sprites(&game_01_set_000, area_message_border);
            draw_sprites(&game_01_set_000, area_message_alert);
#ifdef NONMATCHING
            clip[0].x = port_screen_x(MESSAGE(task)->x) / 32;
            clip[0].y = 0;
            clip[1].x = port_screen_x(MESSAGE(task)->x + MESSAGE_WIDTH) / 32;
#else
            clip[0].x = MESSAGE(task)->x / 32;
            clip[0].y = 0;
            clip[1].x = (MESSAGE(task)->x + MESSAGE_WIDTH) / 32;
#endif
            clip[1].y = (MESSAGE(task)->y + 32) / 32;
            njUserClipping(CLIP_INSIDE, clip);
            draw_scaled_text(MESSAGE(task)->text_x, MESSAGE(task)->text_y,
                             -0.175F, MESSAGE(task)->text, 1);
            njUserClipping(CLIP_DISABLE, clip);
            break;
        }
    }
}
