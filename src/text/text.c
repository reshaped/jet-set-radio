#include "text/text.h"
#include "game.h"
#ifdef DREAMCAST
#include "wide.h"
#endif

void draw_plain_text(int x, int y, float depth, const char *text)
{
    draw_scaled_text(x, y, depth, text, 1);
}

void draw_scaled_text(int x, int y, float depth, const char *text, float scale)
{
    draw_font_text(x, y, depth, text, 0xffffffff, scale, scale);
}

void draw_text(int x, int y, float depth, const char *text, unsigned color)
{
    draw_font_text(x, y, depth, text, color, 1, 1);
}

#if defined(JGR_EU) || defined(JGR_JP)
void draw_stretched_text(int x, int y, float depth, const char *text, float sx,
                         float sy)
{
    draw_font_text(x, y, depth, text, 0xffffffff, sx, sy);
}
#endif

void draw_scaled_color_text(int x, int y, float depth, const char *text,
                            unsigned color, float scale)
{
    draw_font_text(x, y, depth, text, color, scale, scale);
}

void draw_font_text(int x, int y, float depth, const char *text, unsigned color,
                    float sx, float sy)
{
#ifdef DREAMCAST
    float saved_anchor = wide_anchor;
    if (wide_draw && sx == 1.0F) {
        /* at scale 1, widescreen squeezes a half-width cell to 9 pixels and a
         * full-width one to 18. moving wide_anchor to put x on a whole pixel
         * puts every glyph's edges on one */
        float left = port_screen_x(x);
        int pixel = (int)(left + (left < 0 ? -0.5F : 0.5F));
        wide_anchor += (pixel - left) / (1.0F - WIDE_X);
    }
#endif
    if (language == LANGUAGE_JAPANESE) {
        draw_japanese_text(x, y, depth, text, color, sx, sy);
    } else {
        draw_latin_text(x, y, depth, text, color, sx, sy);
    }
#ifdef DREAMCAST
    wide_anchor = saved_anchor;
#endif
}
