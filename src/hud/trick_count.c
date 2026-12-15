#include "timing.h"
#include "hud/trick_display.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

#ifndef strcat
char *strcat(char *dest, const char *src);
#endif

#define TRICK_COUNT_COLOR 0xfff79c00

void init_trick_count(TrickCount *count, int combo)
{
    format_fullwidth(combo, count->text);
    strcat(count->text, combo_suffix[0]);
    count->x = TRICK_START_X;
    count->y = TRICK_LABEL_Y;
    count->z = TRICK_Z;
    count->timer = TRICK_SLIDE_TICKS;
}

void update_trick_count(TrickCount *count)
{
    switch (count->state) {
    case TRICK_SLIDE_IN:
        count->x = (float)TRICK_X + njSin(TRICK_SLIDE_ANGLE(count->timer)) *
                                        TRICK_SLIDE_DISTANCE;
        /* the original calls njSin a second time and drops the result */
        (void)njSin(TRICK_SLIDE_ANGLE(count->timer));
        count->y = TRICK_LABEL_Y;
        --count->timer;
        if (count->timer < 0) {
            count->timer = TRICK_COUNT_HOLD_TICKS;
            count->x = TRICK_X;
            count->y = TRICK_LABEL_Y;
            count->z = TRICK_Z;
            ++count->state;
        }
        break;
    case TRICK_HOLD:
        --count->timer;
        if (count->timer < 0) {
            delete_task(&count->task);
        }
        break;
    }
}

void draw_trick_count(TrickCount *count)
{
#ifdef NONMATCHING
    float saved_anchor = wide_anchor;
    wide_anchor = WIDE_LEFT;
#endif
    draw_text((int)count->x, (int)count->y, count->z, count->text,
              TRICK_COUNT_COLOR);
#ifdef NONMATCHING
    wide_anchor = saved_anchor;
#endif
}
