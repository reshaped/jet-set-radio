#include "timing.h"
#include "textures/interface.h"
#ifdef NONMATCHING
#include <stdint.h>
#include <string.h>
#endif
#include "draw/sprites.h"
#include "hud/digits.h"
#include "hud/meter_assets.h"

float floorf(float);

enum {
    DIGIT_SCRATCH_CAPACITY = 50,
    DIGIT_BLANK = -1,
    TIME_POINT_INDEX = 2,
    TIME_WHOLE_INDEX = 3,
    TIME_POINT_GLYPH = 10
};

#ifdef NONMATCHING
/* negating in unsigned gives INT_MIN a magnitude */
#define COUNT_PLACES(value, count)                                             \
    do {                                                                       \
        int _v = (value);                                                      \
        unsigned _mag = (_v < 0) ? (0U - (unsigned)_v) : (unsigned)_v;         \
        count = 1;                                                             \
        while (_mag >= 10U) {                                                  \
            _mag /= 10U;                                                       \
            count++;                                                           \
        }                                                                      \
    } while (0)
#else
#define COUNT_PLACES(value, count)                                             \
    do {                                                                       \
        int place;                                                             \
        count = 1;                                                             \
        place = 10;                                                            \
        for (;;) {                                                             \
            int next;                                                          \
            if (place > (value))                                               \
                break;                                                         \
            next = place << 2;                                                 \
            next += place;                                                     \
            place = next << 1;                                                 \
            count++;                                                           \
        }                                                                      \
    } while (0)
#endif

#define DRAW_GLYPH(slot, x, y, z, scale)                                       \
    do {                                                                       \
        position_sprites(*(slot), x, y, z);                                    \
        scale_sprites(*(slot), scale, scale);                                  \
        draw_sprites(&game_01_set_000, *(slot));                               \
    } while (0)

void draw_digits(float x, float y, float z, int value, float scale, int style)
{
    signed char digits[DIGIT_SCRATCH_CAPACITY];
    int i;
    SpriteSlot *bank;
    int count;

    COUNT_PLACES(value, count);
    split_digits(value, digits, count);
    bank = digit_sprites[style];
    for (i = count; --i >= 0;) {
        if (digits[i] >= 0) {
            DRAW_GLYPH(bank[digits[i]], x, y, z, scale);
        }
        x += (*bank[0])->sprites->width * scale;
    }
}

void draw_aligned_digits(float x, float y, float z, int value, float scale,
                         int style)
{
    signed char digits[DIGIT_SCRATCH_CAPACITY];
    int i;
    SpriteSlot *bank;
    int count;

    COUNT_PLACES(value, count);
    split_digits(value, digits, count);
    bank = digit_sprites[style];
    for (i = 0; i <= count - 1; i++) {
        x -= (*bank[0])->sprites->width * scale;
        if (digits[i] >= 0) {
            DRAW_GLYPH(bank[digits[i]], x, y, z, scale);
        }
    }
}

void draw_centered_digits(float x, float y, float z, int value, float scale,
                          int style)
{
    signed char digits[DIGIT_SCRATCH_CAPACITY];
    SpriteSlot *bank;
    int count;
    int width;

    COUNT_PLACES(value, count);
    split_digits(value, digits, count);
    bank = digit_sprites[style];
    width = (int)((*bank[0])->sprites->width * scale);
    x -= width * count / 2;
    while (--count >= 0) {
        if (digits[count] >= 0) {
            DRAW_GLYPH(bank[digits[count]], x, y, z, scale);
        }
        x += width;
    }
}

void draw_separated_digits(float x, float y, float z, int value, float scale,
                           int style, int separator)
{
    signed char digits[DIGIT_SCRATCH_CAPACITY];
    SpriteSlot *bank, *separators;
    int i;
    int count;

    COUNT_PLACES(value, count);
    split_digits(value, digits, count);
    bank = digit_sprites[style];
    separators = separator_sprites[style];
    DRAW_GLYPH(separators[separator], x, y, z, scale);
    x += (*separators[separator])->sprites->width * scale;
    for (i = count; --i >= 0;) {
        if (digits[i] >= 0) {
            DRAW_GLYPH(bank[digits[i]], x, y, z, scale);
        }
        x += (*bank[0])->sprites->width * scale;
    }
}

void measure_digits(int value, float scale, int style, int *width, int *height)
{
    int count;
    int scaled_height;
    Sprite *sprite;

    COUNT_PLACES(value, count);
    sprite = (*digit_sprites[style][0])->sprites;
    scaled_height = (int)(sprite->height * scale);
    *width = (int)(sprite->width * scale) * count;
    *height = scaled_height;
}

#ifdef NONMATCHING
/* split total_cs hundredths of a second as split_time does */
static void split_centiseconds(unsigned long long total_cs, signed char *digits,
                               int count)
{
    int frac, whole;
    if (count < TIME_WHOLE_INDEX + 1) {
        return;
    }
    frac = (int)(total_cs % 100ULL);
    whole = (int)(total_cs / 100ULL);
    split_digits(frac, digits, TIME_POINT_INDEX);
    if (digits[1] < 0) {
        digits[1] = 0;
    }
    digits[TIME_POINT_INDEX] = TIME_POINT_GLYPH;
    split_digits(whole, digits + TIME_WHOLE_INDEX, count - TIME_WHOLE_INDEX);
}
#endif

/* a digit's cell is the 0 glyph's width plus TIMER_SPACING, at its scale.
 * the point's cell is POINT_ADVANCE of a whole digit's, and its offset stays
 * in pixels at any scale */
#define TIMER_SPACING (-16.0F)
#define FRACTION_SCALE 0.75F
#define POINT_ADVANCE 0.6F
#define POINT_OFFSET_X 10.0F
#define POINT_OFFSET_Y 44.0F
#pragma opt_loop_invariants off
void draw_time_digits(float x, float y, float z, int ticks, float scale,
                      int style)
{
    signed char digits[DIGIT_SCRATCH_CAPACITY];
    SpriteSlot *bank;
    int count;
    int i;
    int whole;
    float seconds, small;

#ifdef NONMATCHING
    {
        unsigned long long total_cs =
            (ticks > 0) ? (((unsigned long long)ticks * 100ULL +
                            GAME_TICKS_PER_SECOND / 2) /
                           GAME_TICKS_PER_SECOND)
                        : 0ULL;
        whole = (int)(total_cs / 100ULL);
        COUNT_PLACES(whole, count);
        split_centiseconds(total_cs, digits, count + TIME_WHOLE_INDEX);
    }
    (void)seconds;
#else
    seconds = ticks / (float)GAME_TICKS_PER_SECOND;
    whole = (int)seconds;
    COUNT_PLACES(whole, count);
    split_time(seconds, digits, count + TIME_WHOLE_INDEX);
#endif
    bank = digit_sprites[style];
    i = 0;
    if (count + TIME_POINT_INDEX < 0) {
        return;
    }
    small = scale * FRACTION_SCALE;
    do {
        if (i == TIME_POINT_INDEX) {
            x -= ((*bank[0])->sprites->width + TIMER_SPACING) * scale *
                 POINT_ADVANCE;
            DRAW_GLYPH(bank[TIME_POINT_GLYPH], x + POINT_OFFSET_X,
                       y + POINT_OFFSET_Y, z, scale);
        } else if (i < TIME_POINT_INDEX) {
            float baseline;
            x -= ((*bank[0])->sprites->width + TIMER_SPACING) * small;
            baseline = ((*bank[0])->sprites->height * (scale - small)) + y;
            if (digits[i] >= 0) {
                DRAW_GLYPH(bank[digits[i]], x, baseline, z, small);
            }
        } else {
            x -= ((*bank[0])->sprites->width + TIMER_SPACING) * scale;
            if (digits[i] >= 0) {
                DRAW_GLYPH(bank[digits[i]], x, y, z, scale);
            }
        }

        i++;
    } while (i <= count + TIME_POINT_INDEX);
}
#pragma opt_loop_invariants reset

void split_digits(int value, signed char *digits, int count)
{
    int i;
#ifdef NONMATCHING
    unsigned mag;
    if (count <= 0) {
        return;
    }
    mag = (value < 0) ? (0U - (unsigned)value) : (unsigned)value;
    for (i = 0; i < count; i++) {
        if (mag > 0U) {
            digits[i] = (signed char)(mag % 10U);
            mag /= 10U;
        } else {
            digits[i] = DIGIT_BLANK;
        }
    }
    if (digits[0] < 0) {
        digits[0] = 0;
    }
#else
    if (value < 0) {
        value = -value;
    }
    for (i = 0; i < count; i++) {
        if (value > 0) {
            digits[i] = value % 10;
            value /= 10;
        } else {
            digits[i] = DIGIT_BLANK;
        }
    }
    if (digits[0] < 0) {
        digits[0] = 0;
    }
#endif
}

#ifdef NONMATCHING
#define FLOAT_EXPONENT_BITS 0x7f800000U
#define FLOAT_MANTISSA_BITS 0x007fffffU
#define FLOAT_SIGN_BIT 0x80000000U
#define FLOAT_MAGNITUDE_BITS 0x7fffffffU
/* the most whole seconds whose hundredths fit in an int, and those
 * hundredths */
#define MAX_TIME_SECONDS 21474836.0F
#define MAX_CENTISECONDS 2147483600ULL
#endif

void split_time(float seconds, signed char *digits, int count)
{
#ifdef NONMATCHING
    /* -ffast-math lets GCC assume a float is never NaN or infinite. the port
     * tests seconds' bits for NaN, infinity and a sign before any float
     * compare. it rounds the fraction on its own. seconds * 100.0F would lose
     * the last digits of a large time */
    uint32_t bits;
    unsigned long long total_cs;
    if (count < TIME_WHOLE_INDEX + 1) {
        return;
    }
    memcpy(&bits, &seconds, sizeof(bits));
    if ((bits & FLOAT_EXPONENT_BITS) == FLOAT_EXPONENT_BITS) {
        if ((bits & FLOAT_MANTISSA_BITS) != 0U ||
            (bits & FLOAT_SIGN_BIT) != 0U) {
            total_cs = 0ULL;
        } else {
            total_cs = MAX_CENTISECONDS;
        }
    } else if ((bits & FLOAT_SIGN_BIT) != 0U ||
               (bits & FLOAT_MAGNITUDE_BITS) == 0U) {
        total_cs = 0ULL;
    } else if (seconds >= MAX_TIME_SECONDS) {
        total_cs = MAX_CENTISECONDS;
    } else {
        unsigned long long whole = (unsigned long long)seconds;
        float rem = seconds - (float)whole;
        unsigned long long frac =
            (rem > 0.0F) ? (unsigned long long)floorf(rem * 100.0F + 0.5F)
                         : 0ULL;
        total_cs = whole * 100ULL + frac;
        if (total_cs > MAX_CENTISECONDS) {
            total_cs = MAX_CENTISECONDS;
        }
    }
    split_centiseconds(total_cs, digits, count);
#else
    int whole = (int)seconds;

    split_digits((int)floorf(seconds * 100.0F + 0.5F) % 100, digits,
                 TIME_POINT_INDEX);
    if (digits[1] < 0) {
        digits[1] = 0;
    }
    digits[TIME_POINT_INDEX] = TIME_POINT_GLYPH;
    split_digits(whole, digits + TIME_WHOLE_INDEX, count - TIME_WHOLE_INDEX);
#endif
}
