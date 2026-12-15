#include "text/glyphs.h"

void ascii_uv(unsigned char code, float *u0, float *v0, float *u1, float *v1)
{
    int row, col;
    int columns = current_font->columns * 2;
    int index = code - ASCII_FIRST_CODE;
    row = index / columns;
    col = index % columns;

    *u0 = current_font->width / 2.0F * col / current_font->page_size;
    *v0 = current_font->height * row / current_font->page_size;
    *u1 = current_font->width / 2.0F * (col + 1) / current_font->page_size;
    *v1 = current_font->height * (row + 1) / current_font->page_size;
}

void latin_uv(unsigned char code, float *u0, float *v0, float *u1, float *v1)
{
    int row, col;
    int columns = current_font->columns * 2;
    int index = code;
    row = index / columns;
    col = index % columns;

    *u0 = current_font->width / 2.0F * col / current_font->page_size;
    *v0 = current_font->height * row / current_font->page_size;
    *u1 = current_font->width / 2.0F * (col + 1) / current_font->page_size;
    *v1 = current_font->height * (row + 1) / current_font->page_size;
}

void kana_uv(unsigned short code, float *u0, float *v0, float *u1, float *v1)
{
    int row, col;
    int columns = current_font->columns;
    int group = kana_group(code);
    int index = code - kana_bases[group] + kana_offsets[group];
    row = index / columns;
    col = index % columns;

    *u0 = current_font->width * col / current_font->page_size;
    *v0 = current_font->height * row / current_font->page_size;
    *u1 = current_font->width * (col + 1) / current_font->page_size;
    *v1 = current_font->height * (row + 1) / current_font->page_size;
}

void symbol_uv(unsigned short code, float *u0, float *v0, float *u1, float *v1)
{
    int row, col;
    int columns = current_font->columns;
    int index;
    index = symbol_cell(code);
    row = index / columns;
    col = index % columns;

    *u0 = current_font->width * col / current_font->page_size;
    *v0 = current_font->height * row / current_font->page_size;
    *u1 = current_font->width * (col + 1) / current_font->page_size;
    *v1 = current_font->height * (row + 1) / current_font->page_size;
}

void kanji_uv(unsigned short index, float *u0, float *v0, float *u1, float *v1)
{
    int row, col;
    /* every font's columns, which the other functions read from the font */
    int columns = FONT_PAGE_COLUMNS;
    int count = current_font->rows * current_font->columns;
    if (index > count) {
        index -= count;
    }
    row = index / columns;
    col = index % columns;

    *u0 = current_font->width * col / current_font->page_size;
    *v0 = current_font->height * row / current_font->page_size;
    *u1 = current_font->width * (col + 1) / current_font->page_size;
    *v1 = current_font->height * (row + 1) / current_font->page_size;
}
