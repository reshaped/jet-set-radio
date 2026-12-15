#pragma opt_common_subs off
#include "task/factories.h"
#include "vmu/lcd.h"
#ifdef NONMATCHING
#include <sg_lcd.h>
#include "midpoint.h"
#endif

enum {
    LCD_TASK = 2556,
    LCD_PORT = 1, /* PDD_PORT_A1, port A's first expansion socket */
    LCD_NO_MODE = -1,
    LCD_TASK_FLAGS = TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY
};
enum { LCD_INIT, LCD_CHECK_STILL, LCD_WRITE_STILL, LCD_ANIMATE };

LcdImage *lcd_stills[] = {&lcd_images[0],
                          &lcd_images[10],
                          &lcd_images[11],
                          &lcd_images[8],
                          &lcd_images[9],
                          &lcd_images[0],
                          0};
LcdImage *lcd_loop[] = {&lcd_images[1],
                        &lcd_images[2],
                        &lcd_images[3],
                        &lcd_images[4],
                        &lcd_images[5],
                        &lcd_images[6],
                        &lcd_images[7],
                        &lcd_images[6],
                        &lcd_images[5],
                        &lcd_images[4],
                        &lcd_images[3],
                        &lcd_images[2],
                        0};
LcdImage **lcd_animations[] = {lcd_loop, lcd_stills, 0};

enum {
    LCD_STILL_COUNT = sizeof(lcd_stills) / sizeof(lcd_stills[0]) - 1,
    LCD_ANIMATION_COUNT = sizeof(lcd_animations) / sizeof(lcd_animations[0]) - 1
};

/* mode indexes lcd_stills, or lcd_animations while state is LCD_ANIMATE.
 * nothing clears enabled */
typedef struct {
    Task task;
    int state, timer, enabled;
    int mode, last_submitted_mode;
    int interval, frame;
    LcdImage **animation;
#ifdef NONMATCHING
    unsigned phase;
#endif
} LcdTask;

#ifndef NONMATCHING
int pdVmsLcdIsReady(unsigned port);
int pdVmsLcdWrite1(unsigned port, void *data);
#endif
void update_lcd(Task *task);
void draw_lcd(Task *task);
void init_lcd(Task *task);
void destroy_lcd(Task *task);

Task *create_lcd(Task *parent)
{
    Task *task = find_task(LCD_TASK);
    if (!task) {
        task = create_task(parent, update_lcd, draw_lcd, init_lcd, destroy_lcd,
                           sizeof(LcdTask), LCD_TASK, LCD_TASK_FLAGS);
    }
    return task;
}

#define LCD(task) ((LcdTask *)(task))

void init_lcd(Task *task)
{
    LCD(task)->state = LCD_INIT;
    LCD(task)->timer = 0;
    LCD(task)->enabled = 1;
    LCD(task)->mode = LCD_NO_MODE;
    LCD(task)->last_submitted_mode = LCD_NO_MODE;
}

void update_lcd(Task *task)
{
}

void draw_lcd(Task *task)
{
#ifdef NONMATCHING
    /* the GCC port may draw twice a tick. the LCD steps on the final draw
     * only */
    if (port_is_midpoint()) {
        return;
    }
#endif
    switch (LCD(task)->state) {
    case LCD_INIT:
        LCD(task)->state = LCD_CHECK_STILL;
        break;
    case LCD_CHECK_STILL:
        if (!pdVmsLcdIsReady(LCD_PORT)) {
            /* the still goes out again to a VMU put back in */
            LCD(task)->last_submitted_mode = LCD_NO_MODE;
        } else if (LCD(task)->mode != LCD(task)->last_submitted_mode) {
            LCD(task)->state = LCD_WRITE_STILL;
        }
        break;
    case LCD_WRITE_STILL:
        if (LCD(task)->enabled && LCD(task)->mode >= 0 &&
            pdVmsLcdIsReady(LCD_PORT)) {
#ifdef NONMATCHING
            /* the GCC port writes the still again at the next draw when
             * pdVmsLcdWrite1 fails. the original marks it written whatever
             * pdVmsLcdWrite1 returns */
            if (pdVmsLcdWrite1(LCD_PORT, lcd_stills[LCD(task)->mode]) ==
                PDD_LCDERR_OK) {
                LCD(task)->last_submitted_mode = LCD(task)->mode;
                LCD(task)->state = LCD_CHECK_STILL;
            }
#else
            pdVmsLcdWrite1(LCD_PORT, lcd_stills[LCD(task)->mode]);
            LCD(task)->last_submitted_mode = LCD(task)->mode;
            LCD(task)->state = LCD_CHECK_STILL;
#endif
        }
        break;
    /* every |interval| draws, the next frame goes out if the VMU is ready.
     * otherwise it waits for the next interval */
    case LCD_ANIMATE:
#ifdef NONMATCHING
    {
        /* the GCC port counts draws in phase, which wraps at |interval|. the
         * original's timer only grows, and can overflow */
        unsigned period = (LCD(task)->interval < 0)
                              ? (0U - (unsigned)LCD(task)->interval)
                              : (unsigned)LCD(task)->interval;
        if (pdVmsLcdIsReady(LCD_PORT) && LCD(task)->enabled &&
            LCD(task)->mode >= 0 && LCD(task)->phase == 0U) {
            if (!LCD(task)->animation[LCD(task)->frame]) {
                LCD(task)->frame = 0;
            }
            /* the GCC port keeps a frame pdVmsLcdWrite1 refuses for the next
             * interval. the original moves past it */
            if (pdVmsLcdWrite1(LCD_PORT,
                               LCD(task)->animation[LCD(task)->frame]) ==
                PDD_LCDERR_OK) {
                ++LCD(task)->frame;
                LCD(task)->last_submitted_mode = LCD(task)->mode;
            }
        }
        if (period <= 1U || ++LCD(task)->phase >= period) {
            LCD(task)->phase = 0U;
        }
        LCD(task)->timer = (int)LCD(task)->phase;
    }
#else
        if (pdVmsLcdIsReady(LCD_PORT) && LCD(task)->enabled &&
            LCD(task)->mode >= 0 &&
            LCD(task)->timer % LCD(task)->interval == 0) {
            if (!LCD(task)->animation[LCD(task)->frame]) {
                LCD(task)->frame = 0;
            }
            pdVmsLcdWrite1(LCD_PORT, LCD(task)->animation[LCD(task)->frame]);
            ++LCD(task)->frame;
            LCD(task)->last_submitted_mode = LCD(task)->mode;
        }
        ++LCD(task)->timer;
#endif
    break;
    }
}

void destroy_lcd(Task *task)
{
}

void set_lcd_mode(int mode)
{
    LcdTask *lcd;
#ifdef NONMATCHING
    if (mode >= LCD_STILL_COUNT) {
        return;
    }
#endif
    lcd = (LcdTask *)find_task(LCD_TASK);
    if (!lcd) {
        lcd = (LcdTask *)create_lcd(0);
    }
    lcd->state = LCD_CHECK_STILL;
    lcd->mode = mode;
    lcd->last_submitted_mode = LCD_NO_MODE;
    lcd->enabled = 1;
}

void set_lcd_animation(int mode, int interval)
{
    LcdTask *lcd;
#ifdef NONMATCHING
    if (mode < 0 || mode >= LCD_ANIMATION_COUNT || interval == 0) {
        return;
    }
#endif
    lcd = (LcdTask *)find_task(LCD_TASK);
    if (!lcd) {
        lcd = (LcdTask *)create_lcd(0);
    }
    lcd->state = LCD_ANIMATE;
    lcd->mode = mode;
    lcd->enabled = 1;
    lcd->timer = 0;
#ifdef NONMATCHING
    lcd->phase = 0U;
#endif
    lcd->frame = 0;
    lcd->interval = interval;
    lcd->animation = lcd_animations[mode];
}
