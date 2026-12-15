#ifndef JGR_FONT_H
#define JGR_FONT_H

#include "textures/texture.h"

/* textures lists a font's two pages, which hold its glyphs. each page is
 * page_size pixels square, with rows by columns full-width cells of width
 * by height pixels. a half-width cell is half as wide. nothing reads margin */
typedef struct {
    float page_size, margin;
    float width, height;
    int rows, columns;
    TextureList *textures;
} Font;

enum {
    FONT_PAGE_SIZE = 512,
    FONT_PAGE_MARGIN = 2,
    FONT_CELL_WIDTH = 24,
    FONT_CELL_HEIGHT = 24,
    FONT_PAGE_ROWS = 21,
    FONT_PAGE_COLUMNS = 21
};

/* the font text is measured and drawn in: the one set_text_font last
 * selected, or FONTMAIN's before any call */
extern Font *current_font;
/* the pages of FONTMAIN's, FONTBASIC's and FONTSIMPLE's fonts */
extern TextureList font_0, font_1, font_2;

#endif
