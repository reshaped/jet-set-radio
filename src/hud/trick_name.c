#include "timing.h"
#ifdef JGR_JP
#include "game.h"
#endif
#include "hud/trick_display.h"
#ifdef NONMATCHING
#include "wide.h"
#endif

void update_trick_name(TrickName *name)
{
    switch (name->state) {
    case TRICK_SLIDE_IN:
        name->x = (float)TRICK_X +
                  njSin(TRICK_SLIDE_ANGLE(name->timer)) * TRICK_SLIDE_DISTANCE;
        /* the original calls njSin a second time and drops the result */
        (void)njSin(TRICK_SLIDE_ANGLE(name->timer));
        name->y = TRICK_LABEL_Y;
        --name->timer;
        if (name->timer < 0) {
            name->x = TRICK_X;
            name->y = TRICK_LABEL_Y;
            name->z = TRICK_Z;
            ++name->state;
        }
        break;
    case TRICK_HOLD:
        --name->hold;
        if (name->hold < 0) {
            delete_task(&name->task);
        }
        break;
    }
}

void draw_trick_name(TrickName *name)
{
#ifdef NONMATCHING
    float saved_anchor = wide_anchor;
    wide_anchor = WIDE_LEFT;
#endif
#ifdef JGR_JP
    if (!language) {
        draw_font_text((int)name->x, (int)name->y, name->z, name->text,
                       0xffffffff, 0.5F, 1.0F);
    } else
#endif
    {
        draw_text((int)name->x, (int)name->y, name->z, name->text, 0xffffffff);
    }
#ifdef NONMATCHING
    wide_anchor = saved_anchor;
#endif
}
