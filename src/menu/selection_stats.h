#ifndef JGR_SELECTION_STATS_H
#define JGR_SELECTION_STATS_H

#include "text/menu.h"
#include "text/text.h"
#include "draw/rectangle.h"
#include "player/player.h"
#include "game.h"

#define STAT_GREEN 0xff00dc00
/* each bar starts at STAT_BAR_LEFT, and a value of 1 fills STAT_BAR_WIDTH */
#define STAT_BAR_LEFT 524.0F
#define STAT_BAR_WIDTH 86.0F
/* the max_health that fills the power bar */
#define FULL_POWER 150.0F

/* draw the power, technique and graffiti bars of skater slots[selected],
 * each beside its label at positions[language]. the JP release narrows
 * the Japanese labels on the character menu */
static inline void draw_selection_stats(SpritePoint **positions, int *slots,
                                        int selected, int character_menu)
{
    SpritePoint *labels = positions[language];
    SpritePoint *power_label = &positions[language][0];
    HitStats *stats;
    float value;
    int graffiti;
    unsigned long power_color;
    long graffiti_color;

    set_text_font(0);
#ifdef JGR_JP
    if (character_menu && language == 0) {
        draw_font_text(power_label->x, power_label->y, -2.0F, map_text[31],
                       0xffaa0000, 0.68F, 1.0F);
        draw_font_text(labels[1].x, labels[1].y, -2.0F, map_text[32],
                       0xffe6e600, 0.68F, 1.0F);
        draw_font_text(labels[2].x, labels[2].y, -2.0F, map_text[33],
                       0xff0096ff, 0.68F, 1.0F);
    } else
#endif
    {
        draw_text(power_label->x, power_label->y, -2.0F, map_text[31],
                  0xffaa0000);
        draw_text(labels[1].x, labels[1].y, -2.0F, map_text[32], 0xffe6e600);
        draw_text(labels[2].x, labels[2].y, -2.0F, map_text[33], 0xff0096ff);
    }

    stats = skater_settings[slots[selected]];
    power_color = STAT_GREEN;
    value = stats->max_health / FULL_POWER;
    draw_rectangle(STAT_BAR_LEFT, 301.0F,
                   value * STAT_BAR_WIDTH + STAT_BAR_LEFT, 319.0F, -1.5F,
                   power_color, NJD_FILL);

    value = ((1.0F - stats->sprint_speed / stats->speed_limit) *
                 stats->sprint_turn[1] +
             stats->sprint_turn[0]) *
            2.3F;
    draw_rectangle(STAT_BAR_LEFT, 333.0F,
                   value * STAT_BAR_WIDTH + STAT_BAR_LEFT, 351.0F, -1.5F,
                   STAT_GREEN, NJD_FILL);

    graffiti_color = STAT_GREEN;
    graffiti = 3 - stats->graffiti_type;
    /* each step of graffiti_type below 3 fills 30 percent of the bar. each
     * can of spray_capacity past 10 fills 1 percent */
    value = ((graffiti * 16 - graffiti) * 2 + (stats->spray_capacity - 10)) /
            100.0F;
    draw_rectangle(STAT_BAR_LEFT, 365.0F,
                   value * STAT_BAR_WIDTH + STAT_BAR_LEFT, 383.0F, -1.5F,
                   graffiti_color, NJD_FILL);
}

#endif
