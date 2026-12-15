#include "timing.h"
#include "menu/logo.h"
#include "textures/interface.h"
#include "task/task.h"
#include "input/input.h"
#include "draw/rectangle.h"

void init_logo_pages(Task *base)
{
    LogoPages *logo = (LogoPages *)base;
    logo->state = LOGO_START;
    logo->page = 0;
}

void update_logo_pages(Task *base)
{
    LogoPages *logo = (LogoPages *)base;
    if (buttons[0].pressed & PAD_A) {
        find_task(TASK_SCENE);
        logo->state = LOGO_FINISH;
    }

    switch (logo->state) {
    case LOGO_START:
        logo->opacity = 1;
        logo->step = -1.0F / (2 * GAME_TICKS_PER_SECOND);
        logo->fade_reserved = 0;
        logo->visible = 1;
        ++logo->state;
        break;
    case LOGO_FADE_IN:
        logo->opacity += logo->step;
        if (logo->opacity < 0) {
            logo->opacity = 0;
            logo->timer = 5 * GAME_TICKS_PER_SECOND;
            ++logo->state;
        }
        break;
    case LOGO_HOLD:
        logo->visible = 0;
        --logo->timer;
        if (logo->timer < 0) {
            ++logo->state;
        }
        break;
    case LOGO_BEGIN_FADE_OUT:
        logo->opacity = 0;
        logo->step = 1.0F / (2 * GAME_TICKS_PER_SECOND);
        logo->opacity += logo->step;
        logo->fade_reserved = 0;
        logo->visible = 1;
        ++logo->state;
        break;
    case LOGO_FADE_OUT:
        logo->opacity += logo->step;
        if (logo->opacity > 1) {
            logo->opacity = 1;
            ++logo->state;
        }
        break;
    case LOGO_FINISH:
        logo->opacity = 1;
        logo->visible = 1;
        ++logo->page;
        if (logo->page < LOGO_PAGE_COUNT) {
            logo->state = LOGO_START;
        } else {
            delete_task(base);
        }
        break;
    }
}

void draw_logo_pages(Task *base)
{
    LogoPageSet pages = logo_pages;
    SpriteList *page;
#ifdef NONMATCHING
    if (((LogoPages *)base)->page >= LOGO_PAGE_COUNT) {
        return;
    }
#endif
    page = pages.list[((LogoPages *)base)->page];

    position_sprites(page, 0, 0, -3);
    draw_sprites(&segalogo_01_set_000, page);
    if (((LogoPages *)base)->visible) {
        draw_rectangle(0, 0, 640, 480, -2,
                       (unsigned)(((LogoPages *)base)->opacity * 255) << 24,
                       0x60);
    }
}
