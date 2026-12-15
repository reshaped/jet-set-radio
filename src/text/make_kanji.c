#define KANJI_GLYPH
#include "text/full_width_glyph.h"

/* the cells in one of current_font's pages. the asm loads the font into R3
 * and rows through R2, as the original does */
static inline int page_cells(void)
{
#ifdef __MWERKS__
    enum {
        rows_at = MEMBER_OFFSET(Font, rows),
        columns_at = MEMBER_OFFSET(Font, columns)
    };
    register int rows, columns;
    /* clang-format off */
    asm {
        MOV.L current_font, R2
        MOV.L @R2, R3
        MOV.L @(rows_at,R3), R2
        MOV R2, rows
        MOV.L @(columns_at,R3), columns
    }
    /* clang-format on */
    return rows * columns;
#else
    return current_font->rows * current_font->columns;
#endif
}

void make_kanji(Sprite *glyph, int x, int y, float depth, unsigned short code,
                float sx, float sy, unsigned color)
{
    int index = kanji_index(code);
    if (index <= page_cells()) {
        glyph->texture = 0;
    } else {
        glyph->texture = 1;
    }
    set_full_width_glyph(glyph, x, y, sx, sy, color);
    kanji_uv(index, &glyph->u0, &glyph->v0, &glyph->u1, glyph_v1(glyph));
}

#ifdef NONMATCHING
void make_kanji_by_index(Sprite *glyph, int x, int y, float depth,
                         unsigned short index, float sx, float sy,
                         unsigned color)
{
    (void)depth;
    if (index <= page_cells()) {
        glyph->texture = 0;
    } else {
        glyph->texture = 1;
    }
    set_full_width_glyph(glyph, x, y, sx, sy, color);
    kanji_uv(index, &glyph->u0, &glyph->v0, &glyph->u1, glyph_v1(glyph));
}
#endif
