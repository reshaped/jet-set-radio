#include "text/glyphs.h"
#include "text/text.h"

#define FONT_INITIALIZER(resource)                                             \
    {FONT_PAGE_SIZE, FONT_PAGE_MARGIN,  FONT_CELL_WIDTH, FONT_CELL_HEIGHT,     \
     FONT_PAGE_ROWS, FONT_PAGE_COLUMNS, &(resource)}

Sprite glyphs[GLYPH_CAPACITY];

static Font font0 = FONT_INITIALIZER(font_0);
static Font font1 = FONT_INITIALIZER(font_1);
static Font font2 = FONT_INITIALIZER(font_2);
static Font *fonts[TEXT_FONT_SLOT_COUNT] = {&font0, &font1, &font2, 0};
Font *current_font = &font0;

void set_text_font(int id)
{
#ifdef NONMATCHING
    if (id < 0 || id >= TEXT_FONT_SLOT_COUNT) {
        return;
    }
#endif
    current_font = fonts[id];
}
