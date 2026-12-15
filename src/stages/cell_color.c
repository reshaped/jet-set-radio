#include "stages/cell_color_args.h"
#include "task/stack.h"

#ifdef __MWERKS__
/* set_cell_colors's register arguments. the caller pushes the secondary
 * green and blue, which do not fit in R4 to R7 */
typedef void (*ColorCall)(unsigned char, unsigned char, unsigned char,
                          unsigned char, float, float, float);

static inline ColorCall color_call(void)
{
    register ColorCall fn;
    /* clang-format off */
    asm { MOV.L set_cell_colors, fn }
    /* clang-format on */
    return fn;
}
#endif

void select_cell_colors(int cell)
{
#ifdef __MWERKS__
    register const CellColorLight *table;
    /* clang-format off */
    asm {
        MOV.L cell_colors, R0
        MOV.L @R0, R2
        MOV R2, table
    }
/* clang-format on */
#else
    const CellColorLight *table = cell_colors;
#endif

    if (table)
    {
        unsigned offset = ((cell << 3) + (unsigned)cell) * sizeof(unsigned);
#ifdef __MWERKS__
        push_int_argument(COLOR_FIELD(table, offset, secondary.blue, unsigned));
        push_int_argument(
            COLOR_FIELD(table, offset, secondary.green, unsigned));
        {
            register const CellColorLight *red_base, *blue_base, *z_base,
                *green_base, *y_base;
            const float *px, *py, *pz;
            float x, y, z;
            const signed char *red;
            const unsigned *blue, *green;
            unsigned b, g;
            signed char secondary_red;
            ColorCall fn;

            /* clang-format off */
            asm { .set noreorder }
            /* clang-format on */
            px = (const float *)((const char *)&table->direction.x + offset);
            /* clang-format off */
            asm {
                .set reorder
                MOV R2, R6
                MOV R2, R5
                MOV R2, R3
                MOV R2, R4
                MOV R6, red_base
                MOV R5, blue_base
                MOV R3, z_base
                MOV R4, green_base
                .set noreorder
            }
            /* clang-format on */
            pz = (const float *)((const char *)&z_base->direction.z + offset);
            /* clang-format off */
            asm {
                .set reorder
                MOV R2, y_base
                .set noreorder
            }
            /* clang-format on */
            z = *pz;
            py = (const float *)((const char *)&y_base->direction.y + offset);
            /* clang-format off */
            asm { .set reorder }
            /* clang-format on */
            x = *px;
            red = (const signed char *)&red_base->secondary.red;
            blue = &blue_base->primary.blue;
            /* clang-format off */
            asm { .set noreorder }
            /* clang-format on */
            secondary_red = *(const signed char *)((const char *)red + offset);
            green = &green_base->primary.green;
            fn = color_call();
            /* clang-format off */
            asm { .set reorder }
            /* clang-format on */
            b = *(const unsigned *)((const char *)blue + offset);
            y = *py;
            g = *(const unsigned *)((const char *)green + offset);
            fn(COLOR_FIELD(table, offset, primary.red, signed char), g, b,
               secondary_red, x, y, z);
        }
        pop_argument_pair();
#else
        set_cell_colors(CELL_COLOR_ARGS(table, offset));
#endif
    }
}
