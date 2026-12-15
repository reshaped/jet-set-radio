#ifndef JGR_LCD_H
#define JGR_LCD_H

enum { LCD_ROWS = 32, LCD_ROW_BYTES = 6, LCD_IMAGE_COUNT = 12 };

/* one bit a pixel. pdVmsLcdWrite1 writes an image as it is stored,
 * unflipped */
typedef unsigned char LcdImage[LCD_ROWS][LCD_ROW_BYTES];
extern LcdImage lcd_images[LCD_IMAGE_COUNT];

/* set_lcd_mode's modes. LCD_DEFAULT_ALT shows LCD_DEFAULT's image */
enum {
    LCD_STOP = -1,
    LCD_DEFAULT = 0,
    LCD_SUCCESS = 1,
    LCD_ERROR = 2,
    LCD_SAVING = 3,
    LCD_LOADING = 4,
    LCD_DEFAULT_ALT = 5
};

/* set_lcd_animation's modes */
enum { LCD_ANIM_LOOP = 0, LCD_ANIM_CYCLE_STILLS = 1 };

/* both calls drive the LCD of the VMU in port A's first socket. either
 * creates the LCD task if there is none */

/* show mode's still in place of any animation, and again on a VMU put back
 * in. mode is LCD_DEFAULT to LCD_DEFAULT_ALT, or LCD_STOP to stop writing and
 * leave the LCD's picture as it is. the GCC port ignores a higher mode. the
 * original indexes its table of stills with a higher mode too */
void set_lcd_mode(int mode);

/* cycle mode's frames, from the first again after the last. the first goes out
 * at the next draw, and the rest |interval| draws apart. mode is LCD_ANIM_LOOP
 * or LCD_ANIM_CYCLE_STILLS, and interval isn't 0. the GCC port ignores any
 * other call. the original indexes its table of animations with any mode. it
 * also divides by an interval of 0 */
void set_lcd_animation(int mode, int interval);

#endif
