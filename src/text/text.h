#ifndef JGR_TEXT_H
#define JGR_TEXT_H

enum { LANGUAGE_COUNT = 6 };
/* a string for each enum Language */
typedef const char *LocalizedText[LANGUAGE_COUNT];

/* loading_width is each loading message's width in pixels. save_text points
 * at the save prompt's question, yes and no, in that order */
extern short loading_width[LANGUAGE_COUNT];
extern char *loading_messages[LANGUAGE_COUNT];
extern LocalizedText *save_text[3];

/* the fonts of FONTMAIN, FONTBASIC and FONTSIMPLE, and none */
enum TextFont {
    TEXT_FONT_MAIN = 0,
    TEXT_FONT_BASIC = 1,
    TEXT_FONT_SIMPLE = 2,
    TEXT_FONT_NONE = 3
};

/* select the font text is measured and drawn in, a TextFont. after
 * TEXT_FONT_NONE, no text may be measured or drawn until a later call
 * selects a font */
void set_text_font(int id);

/* text is a string of characters and escapes. under Japanese, a byte from
 * 0x80 starts a two-byte Shift-JIS character. under any other language, a
 * byte from 0x80 to 0x9f starts a two-byte symbol. a two-byte character
 * takes a full-width cell, and any other character a half-width cell. an
 * LF is a half-width character, not a line break. $ starts an escape:
 *
 *   $n      move down a line and back to x
 *   $m      move down a line and a third and back to x
 *   $c[d]   draw what follows in color text_color(d - '0')
 *
 * $c[d] is five bytes, and only d is read. its brackets are required but
 * never checked. any other escape is two bytes that draw nothing. text must
 * end on a whole character or escape */

/* the width in pixels of text's first line, up to a NUL, a $n or an LF. a
 * $c[d] counts nothing, and the line may hold no other escape. the sum of
 * the cells' widths is scaled, then truncated. a draw truncates each scaled
 * advance instead, so it can end short of the width */
/* @bug the original never returns when the line holds any other escape */
int line_width(const char *text);
int scaled_line_width(const char *text, float scale);

/* the width of all of text as one line, measured as line_width measures a
 * line. $n counts nothing, and an LF a half-width cell. text may hold no
 * escape but $n and $c[d]. a null text measures 0 */
int plain_full_width(const char *text);
int full_text_width(const char *text, float scale);

/* draw text with its first glyph at x, y. sx scales widths and advances,
 * and sy heights and lines. at most 256 glyphs may lie from -24 to 640 in x
 * and -24 to 480 in y. the font must have a cell for every character. the
 * original checks neither, and the port draws what it can. a draw without
 * a color argument draws white, and one without a scale draws at 1 */
void draw_plain_text(int x, int y, float depth, const char *text);
void draw_text(int x, int y, float depth, const char *text, unsigned color);
#if defined(JGR_EU) || defined(JGR_JP)
void draw_stretched_text(int x, int y, float depth, const char *text, float sx,
                         float sy);
#endif
void draw_scaled_text(int x, int y, float depth, const char *text, float scale);
void draw_scaled_color_text(int x, int y, float depth, const char *text,
                            unsigned color, float scale);
void draw_font_text(int x, int y, float depth, const char *text, unsigned color,
                    float sx, float sy);
/* draw_font_text's halves: draw_japanese_text under Japanese, and
 * draw_latin_text under any other language */
void draw_japanese_text(int x, int y, float depth, const char *text,
                        unsigned color, float sx, float sy);
void draw_latin_text(int x, int y, float depth, const char *text,
                     unsigned color, float sx, float sy);

#endif
