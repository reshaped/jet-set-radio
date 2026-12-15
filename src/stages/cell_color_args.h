#ifndef JGR_CELL_COLOR_ARGS_H
#define JGR_CELL_COLOR_ARGS_H

#include "stages/lights.h"

/* COLOR_FIELD reads field, as type, from the entry offset bytes into table.
 * each red reads as one signed byte, which matches the original's MOV.B. the
 * callees take unsigned char, so the byte passes the same value as the word */
#define COLOR_FIELD(table, offset, field, type)                                \
    (*(const type *)((const char *)&(table)->field + (offset)))
#define CELL_COLOR_ARGS(table, offset)                                         \
    COLOR_FIELD(table, offset, primary.red, signed char),                      \
        COLOR_FIELD(table, offset, primary.green, unsigned),                   \
        COLOR_FIELD(table, offset, primary.blue, unsigned),                    \
        COLOR_FIELD(table, offset, secondary.red, signed char),                \
        COLOR_FIELD(table, offset, secondary.green, unsigned),                 \
        COLOR_FIELD(table, offset, secondary.blue, unsigned),                  \
        COLOR_FIELD(table, offset, direction.x, float),                        \
        COLOR_FIELD(table, offset, direction.y, float),                        \
        COLOR_FIELD(table, offset, direction.z, float)

#endif
