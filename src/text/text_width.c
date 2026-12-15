#include "text/text.h"
#include "text/glyphs.h"
#include "game.h"

int line_width(const char *text)
{
    return scaled_line_width(text, 1);
}

int full_text_width(const char *text, float scale)
{
    int width = 0;
#ifdef NONMATCHING
    if (!text || !current_font) {
        return 0;
    }
    while (*text) {
        unsigned char lead = (unsigned char)*text;
        int is_pair =
            (language == LANGUAGE_JAPANESE)
                ? (lead >= TEXT_LEAD_MIN)
                : (lead >= TEXT_LEAD_MIN && lead < TEXT_LATIN_SYMBOL_END);
        if (is_pair) {
            if (!text[1]) {
                break;
            }
            width += current_font->width;
            text += TEXT_PAIR_BYTES;
        } else if (lead == '$') {
            if (!text[1]) {
                break;
            }
            switch ((unsigned char)text[1]) {
            case 'c':
                if (!text[2] || !text[3] || !text[4]) {
                    return (int)(width * scale);
                }
                text += TEXT_COLOR_ESCAPE_BYTES;
                break;
            case 'n':
            case 'm':
            default:
                text += TEXT_ESCAPE_BYTES;
                break;
            }
        } else {
            width += current_font->width / 2.0F;
            ++text;
        }
    }
    return (int)(width * scale);
#else
    if (!text) {
        return 0;
    }
    /* a char is signed, so *text < TEXT_LEAD_MIN holds for every byte, and
     * the two-byte branch never runs. each byte of a two-byte character
     * counts half a cell, so the character counts a full cell */
    while (*text) {
        if (*text < TEXT_LEAD_MIN) {
            if (*text == '$') {
                /* @bug a $ before any byte but c or n leaves text where it
                 * is, so the scan loops forever */
                switch (text[1]) {
                case 'c':
                    text += TEXT_COLOR_ESCAPE_BYTES;
                    break;
                case 'n':
                    text += TEXT_ESCAPE_BYTES;
                    break;
                }
            } else {
                width += current_font->width / 2.0F;
                ++text;
            }
        } else {
            width += current_font->width;
            text += TEXT_PAIR_BYTES;
        }
    }
    return (int)(width * scale);
#endif
}

int scaled_line_width(const char *text, float scale)
{
    int width = 0;
#ifdef NONMATCHING
    if (!text || !current_font) {
        return 0;
    }
    if (language == LANGUAGE_JAPANESE) {
        while (*text != '\n' && *text) {
            if ((unsigned char)*text < TEXT_LEAD_MIN) {
                if (*text == '$') {
                    if (!text[1]) {
                        break;
                    }
                    switch ((unsigned char)text[1]) {
                    case 'c':
                        if (!text[2] || !text[3] || !text[4]) {
                            return (int)(width * scale);
                        }
                        text += TEXT_COLOR_ESCAPE_BYTES;
                        break;
                    case 'n':
                    case 'm':
                        return (int)(width * scale);
                    default:
                        text += TEXT_ESCAPE_BYTES;
                        break;
                    }
                } else {
                    width += current_font->width / 2.0F;
                    ++text;
                }
            } else {
                if (!text[1]) {
                    break;
                }
                width += current_font->width;
                text += TEXT_PAIR_BYTES;
            }
        }
        return (int)(width * scale);
    } else {
        while (*text != '\n' && *text) {
            unsigned char lead = (unsigned char)*text;
            if (lead >= TEXT_LEAD_MIN && lead < TEXT_LATIN_SYMBOL_END) {
                if (!text[1]) {
                    break;
                }
                width += current_font->width;
                text += TEXT_PAIR_BYTES;
            } else if (lead == '$') {
                if (!text[1]) {
                    break;
                }
                switch ((unsigned char)text[1]) {
                case 'c':
                    if (!text[2] || !text[3] || !text[4]) {
                        return (int)(width * scale);
                    }
                    text += TEXT_COLOR_ESCAPE_BYTES;
                    break;
                case 'n':
                case 'm':
                    return (int)(width * scale);
                default:
                    text += TEXT_ESCAPE_BYTES;
                    break;
                }
            } else {
                width += current_font->width / 2.0F;
                ++text;
            }
        }
    }
    return (int)(width * scale);
#else
    /* as in full_text_width, a char is signed, so no byte reaches either
     * two-byte branch. a two-byte character counts two half cells */
    if (language == LANGUAGE_JAPANESE) {
        while (*text != '\n' && *text) {
            if (*text < TEXT_LEAD_MIN) {
                if (*text == '$') {
                    /* @bug here and in the loop below, a $ before any byte
                     * but c or n leaves text where it is, so the scan loops
                     * forever */
                    switch (text[1]) {
                    case 'c':
                        text += TEXT_COLOR_ESCAPE_BYTES;
                        break;
                    case 'n':
                        return (int)(width * scale);
                    }
                } else {
                    width += current_font->width / 2.0F;
                    ++text;
                }
            } else {
                width += current_font->width;
                text += TEXT_PAIR_BYTES;
            }
        }
        return (int)(width * scale);
    } else {
        while (*text != '\n' && *text) {
            if (*text >= TEXT_LEAD_MIN && *text < TEXT_LATIN_SYMBOL_END) {
                width += current_font->width;
                text += TEXT_PAIR_BYTES;
            } else if (*text == '$') {
                switch (text[1]) {
                case 'c':
                    text += TEXT_COLOR_ESCAPE_BYTES;
                    break;
                case 'n':
                    return (int)(width * scale);
                }
            } else {
                width += current_font->width / 2.0F;
                ++text;
            }
        }
    }
    return (int)(width * scale);
#endif
}
