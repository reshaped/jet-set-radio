#include "garage_menu.h"
#include "timing.h"
#include "text/menu.h"
#include "save/settings.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "menu/garage_menu.h"
#include "text/text.h"

enum {
    NOTICE_START,
    NOTICE_FADE_IN,
    NOTICE_READ,
    NOTICE_FADE_OUT,
    NOTICE_LEAVE
};

void init_garage_notice(Task *task)
{
    GarageNotice *notice = (GarageNotice *)task;
    notice->state = NOTICE_START;
    notice->ticks = 0;
    if (game_settings.progress[PROGRESS_GRIND_SQUARE] == MISSION_CLEARED) {
        notice->text = map_text[71];
        garage_notice_seen[STORY_NOTICE_GRIND_SQUARE] = 1;
    } else if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED) {
        notice->text = map_text[70];
        garage_notice_seen[STORY_NOTICE_SHIBUYA_3] = 1;
    } else {
        notice->text = map_text[69];
        garage_notice_seen[STORY_NOTICE_START] = 1;
    }
}

void destroy_garage_notice(Task *task)
{
}

#pragma opt_common_subs off
#define NOTICE(task) ((GarageNotice *)(task))

void update_garage_notice(Task *task)
{
    switch (NOTICE(task)->state) {
    case NOTICE_START:
        NOTICE(task)->state = NOTICE_FADE_IN;
        NOTICE(task)->fade = (FadeTask *)create_fade_task(task);
        begin_fade(NOTICE(task)->fade, 0xff000000,
                   -(SCREEN_FADE_STEP * MOTION_STEP));
        break;
    case NOTICE_FADE_IN:
        if (!get_fade_state(NOTICE(task)->fade)) {
            NOTICE(task)->state = NOTICE_READ;
            delete_task_reparent_child(&NOTICE(task)->fade->task);
        }
        break;
    case NOTICE_READ:
        if (NOTICE(task)->ticks++ > 3 * GAME_TICKS_PER_SECOND) {
            NOTICE(task)->fade = (FadeTask *)create_fade_task(task);
            begin_fade(NOTICE(task)->fade, 0xff000000,
                       (SCREEN_FADE_STEP * MOTION_STEP));
            NOTICE(task)->state = NOTICE_FADE_OUT;
        }
        break;
    case NOTICE_FADE_OUT:
        if (!get_fade_state(NOTICE(task)->fade)) {
            NOTICE(task)->state = NOTICE_LEAVE;
        }
        break;
    case NOTICE_LEAVE:
        set_garage_selection(GARAGE_CAROUSEL);
        break;
    }
}

void draw_garage_notice(Task *task)
{
    set_text_font(0);
    draw_text(320 - (plain_full_width(NOTICE(task)->text) >> 1), 228, -0.15F,
              NOTICE(task)->text, 0xffffffff);
}
