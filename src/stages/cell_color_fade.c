#include "stages/cell_color_args.h"
#include "task/stack.h"

#ifdef __MWERKS__
/* fade_cell_colors's register arguments. the caller pushes the secondary
 * green and blue, which do not fit in R4 to R7 */
typedef void (*ColorFadeCall)(unsigned char, unsigned char, unsigned char,
                              unsigned char, float, float, float, float);

static inline ColorFadeCall color_fade_call(void)
{
    register ColorFadeCall fn;
    /* clang-format off */
    asm { MOV.L fade_cell_colors, fn }
    /* clang-format on */
    return fn;
}
#endif

void fade_to_cell_colors(int cell, int ticks)
{
    const CellColorLight *table = cell_colors;
    if (table) {
        unsigned offset = ((cell << 3) + (unsigned)cell) * sizeof(unsigned);
#ifdef __MWERKS__
        push_int_argument(COLOR_FIELD(table, offset, secondary.blue, unsigned));
        push_int_argument(
            COLOR_FIELD(table, offset, secondary.green, unsigned));
        {
            float duration = (unsigned)ticks;
            color_fade_call()(
                COLOR_FIELD(table, offset, primary.red, signed char),
                COLOR_FIELD(table, offset, primary.green, unsigned),
                COLOR_FIELD(table, offset, primary.blue, unsigned),
                COLOR_FIELD(table, offset, secondary.red, signed char),
                COLOR_FIELD(table, offset, direction.x, float),
                COLOR_FIELD(table, offset, direction.y, float),
                COLOR_FIELD(table, offset, direction.z, float), duration);
        }
        pop_argument_pair();
#else
        fade_cell_colors(CELL_COLOR_ARGS(table, offset), (unsigned)ticks);
#endif
    }
}
