#pragma opt_common_subs off
#pragma opt_propagation off
#include "text/menu.h"
#include "runtime.h"
#include "textures/interface.h"
#include "task/stage.h"
#include "graffiti/graffiti.h"
#include "game.h"
#include "hud/trick_display.h"
#include "draw/sprites.h"
#include "text/text.h"
#ifdef NONMATCHING
#include "port.h"
#include "wide.h"
#endif
#include "hud/meter_assets.h"

#define CANS_PER_ROW 5
#define SHOW_CAN_COUNT 10
/* FIRST_ROW_Y and SECOND_ROW_Y are the cans' two rows, as offsets from the
 * meter's y. CAN_PITCH is the space between the cans of a row */
#define FIRST_ROW_Y (-28)
#define SECOND_ROW_Y (-56)
#define CAN_PITCH 18.0F
/* a count of SHOW_CAN_COUNT or more draws one can icon and the number beside
 * it. these are their offsets from the meter's position. a count of
 * SHOWN_COUNT_LIMIT or more draws no number */
#define COUNT_ICON_Y (-51)
#define COUNT_X 34
#define COUNT_Y (-24)
#define SHOWN_COUNT_LIMIT 100
/* the notice's left edge at rest, its row and its depth. German and Spanish
 * text starts further left */
#define NOTICE_REST_X 450
#define NOTICE_Y 400
#define NOTICE_Z (-0.1F)
#define GERMAN_NOTICE_SHIFT 30
#define SPANISH_NOTICE_SHIFT 110
/* game_menu_text slots: the notice's format for its number, and the text
 * drawn after it */
enum { TAG_NUMBER = 12, TAG_SUFFIX = 13 };

#define DRAW_CAN(index, offset)                                                \
    do {                                                                       \
        x = meter->position.x + (index) * CAN_PITCH;                           \
        y = meter->position.y + (offset);                                      \
        z = meter->position.z;                                                 \
        position_sprites(*icon, x, y, z);                                      \
        draw_sprites(&game_01_set_000, *icon);                                 \
    } while (0)

void draw_graffiti_meter(GraffitiMeter *meter)
{
    char text[256], number[10];
    int i, x, y;
    float z;
    SpriteList **icon;
    int timer;

    if (stage_flags() & STAGE_HIDE_GRAFFITI_HUD) {
        return;
    }
#ifdef NONMATCHING
    wide_anchor = WIDE_LEFT;
#endif
    if (meter->displayed <= CANS_PER_ROW) {
        icon = &game_spray_sprite;
        for (i = 0; i < meter->displayed; ++i) {
            DRAW_CAN(i, FIRST_ROW_Y);
        }
    } else if (meter->displayed < SHOW_CAN_COUNT) {
        /* the first row is full. the if around its loop is always true, as
         * it is in the original's code */
        i = 0;
        if (i < CANS_PER_ROW) {
            icon = &game_spray_sprite;
            do {
                DRAW_CAN(i, FIRST_ROW_Y);
                ++i;
            } while (i < CANS_PER_ROW);
        }
        icon = &game_spray_sprite;
        for (i = CANS_PER_ROW; i < meter->displayed; ++i) {
            DRAW_CAN(i - CANS_PER_ROW, SECOND_ROW_Y);
        }
    } else {
        x = meter->position.x;
        y = meter->position.y + COUNT_ICON_Y;
        z = meter->position.z;
        position_sprites(game_spray_count_sprite, x, y, z);
        draw_sprites(&game_01_set_000, game_spray_count_sprite);
        x = meter->position.x + COUNT_X;
        y = meter->position.y + COUNT_Y;
        z = meter->position.z;
        if (meter->displayed < SHOWN_COUNT_LIMIT) {
            format_fullwidth(meter->displayed, text);
            if (meter->full) {
                draw_scaled_color_text(x, y, z, text, SPRAY_COUNT_FULL_COLOR,
                                       1);
            } else {
                draw_text(x, y, z, text, meter->count_color);
            }
        }
    }

    timer = meter->notice_timer;
    if (timer < GRAFFITI_NOTICE_TICKS && meter->notice_visible) {
        float left;
#if defined(JGR_JP) || defined(JGR_EU)
        float scale;
#endif
        int width;
#ifdef NONMATCHING
        wide_anchor = WIDE_RIGHT;
#endif
        /* the notice eases in from past the right edge, rests and eases back
         * out */
        if (timer < -GRAFFITI_NOTICE_HOLD) {
            left = NOTICE_REST_X + 2 * (timer + GRAFFITI_NOTICE_HOLD) *
                                       (timer + GRAFFITI_NOTICE_HOLD);
        } else if (timer > GRAFFITI_NOTICE_HOLD) {
            left = NOTICE_REST_X + 2 * (timer - GRAFFITI_NOTICE_HOLD) *
                                       (timer - GRAFFITI_NOTICE_HOLD);
        } else {
            left = NOTICE_REST_X;
        }
        format_fullwidth(meter->notice_id, number);
        {
            const char ***strings = &game_menu_text;
            sprintf(text, (*strings)[TAG_NUMBER], number);
        }
#if defined(JGR_JP) || defined(JGR_EU)
        switch (language) {
        case LANGUAGE_JAPANESE:
        case LANGUAGE_ENGLISH:
        default:
            scale = 0.5F;
            break;
        case LANGUAGE_FRENCH:
            scale = 1;
            break;
        case LANGUAGE_GERMAN:
            scale = 1;
            left -= GERMAN_NOTICE_SHIFT;
            break;
        case LANGUAGE_SPANISH:
            scale = 1;
            left -= SPANISH_NOTICE_SHIFT;
            break;
        }
        width = full_text_width(text, scale);
        draw_font_text(left, NOTICE_Y, NOTICE_Z, text, meter->notice_color,
                       scale, 1);
        draw_font_text(left + width, NOTICE_Y, NOTICE_Z,
                       game_menu_text[TAG_SUFFIX], meter->notice_color, scale,
                       1);
#else
        width = full_text_width(text, 0.5F);
        draw_font_text(left, NOTICE_Y, NOTICE_Z, text, meter->notice_color,
                       0.5F, 1);
        draw_text(left + width, NOTICE_Y, NOTICE_Z, game_menu_text[TAG_SUFFIX],
                  meter->notice_color);
#endif
#ifdef NONMATCHING
        if (!port_is_midpoint()) {
            ++meter->notice_timer;
        }
#else
        ++meter->notice_timer;
#endif
    }
#ifdef NONMATCHING
    wide_anchor = WIDE_MIDDLE;
#endif
}
