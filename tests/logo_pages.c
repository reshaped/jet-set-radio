#include <assert.h>
#include "draw/rectangle.h"
#include "input/input.h"
#include "menu/logo.h"
#include "textures/interface.h"

/* a page's hold lasts 5 seconds, 150 ticks at 30 a second. with its two
 * fades of 2 seconds, the page still ends well inside PAGE_TICK_LIMIT */
#define HOLD_TICKS 150
#define PAGE_TICK_LIMIT 300

Buttons buttons[INPUT_PAD_COUNT];
TextureList segalogo_01_set_000;
static unsigned drawn, overlays;
static LogoPages logo;

Task *find_task(int id)
{
    assert(id == TASK_SCENE);
    return 0;
}

void delete_task(Task *task)
{
    assert(task == &logo.task);
    task->flags |= TASK_DELETE;
}

void position_sprites(SpriteList *list, float x, float y, float depth)
{
    assert(list == logo_pages.list[logo.page]);
    assert(x == 0 && y == 0 && depth == -3);
}

void draw_sprites(TextureList *textures, SpriteList *list)
{
    assert(textures == &segalogo_01_set_000);
    assert(list->count == 1 && list->sprites->texture == logo.page);
    ++drawn;
}

void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags)
{
    assert(logo.visible && color == (unsigned)(logo.opacity * 255) << 24);
    ++overlays;
}

int main(void)
{
    unsigned page;
    init_logo_pages(&logo.task);
    for (page = 0; page < LOGO_PAGE_COUNT; ++page) {
        assert(logo.page == page && !logo.task.flags);
        update_logo_pages(&logo.task);
        draw_logo_pages(&logo.task);
        assert(drawn == page + 1 && overlays == drawn);
        if (page == 0) {
            int ticks = 0;
            while (logo.page == page && ticks++ < PAGE_TICK_LIMIT) {
                update_logo_pages(&logo.task);
                assert(logo.opacity >= 0 && logo.opacity <= 1);
            }
            assert(ticks > HOLD_TICKS && ticks < PAGE_TICK_LIMIT);
        } else {
            buttons[0].pressed = PAD_A;
            update_logo_pages(&logo.task);
            buttons[0].pressed = 0;
        }
    }
    assert(logo.page == LOGO_PAGE_COUNT && (logo.task.flags & TASK_DELETE));
    draw_logo_pages(&logo.task);
    assert(drawn == LOGO_PAGE_COUNT && overlays == drawn);
    return 0;
}
