/* the arithmetic takes sheet cell n to show the digit n + 1. it takes cell 9 to
 * show 0. so cell value % 10 shows the last digit of value + 1 */
#include "draw/player_digits.h"
#include "ninja_memory.h"
#include "motion/motion.h"
#include "draw/sprite_quad.h"

enum { PLAYER_DIGIT_TEXTURE = 515 };

/* the sheet is DIGIT_COLUMNS cells across, each DIGIT_CELL_U of its width.
 * the two digits step a row by different fractions of its height */
enum { DIGIT_COLUMNS = 4 };
#define DIGIT_CELL_U 0.25F
#define RIGHT_DIGIT_CELL_V 0.32F
#define LEFT_DIGIT_CELL_V 0.33F

typedef struct {
    Vec3 points[4];
} DigitPositions;
typedef struct {
    float values[4];
} DigitUVs;

/* CodeWarrior copies a table as one struct. it reaches a vertex's field by a
 * byte offset from the first vertex. other compilers take memcpy and
 * offsetof */
#ifdef __MWERKS__
#define COPY_TABLE(out, type, data) ((out) = *(const type *)&(data))
#define VERTEX_FIELD(type, member, offset)                                     \
    (*(type *)((char *)&vertices[0].member + (offset)))
#else
#include <stddef.h>
#include <string.h>
#define COPY_TABLE(out, type, data) memcpy(&(out), (data), sizeof(type))
#define VERTEX_FIELD(type, member, offset)                                     \
    (*(type *)((char *)&vertices + offsetof(SpriteVertex, member) + (offset)))
#endif

#define COORD(table, offset) (*(float *)((char *)&(table) + (offset)))

/* the type of SpriteVertex's col in each build */
#ifdef NONMATCHING
typedef Uint32 DigitColor;
#else
typedef unsigned DigitColor;
#endif

#define FILL_DIGIT(src, dst, uv_offset, vertex_offset)                         \
    do {                                                                       \
        njMemCopy(dst, src, sizeof(Vec3));                                     \
        VERTEX_FIELD(float, u, vertex_offset) = du + COORD(u, uv_offset);      \
        VERTEX_FIELD(float, v, vertex_offset) = dv + COORD(v, uv_offset);      \
        VERTEX_FIELD(DigitColor, col, vertex_offset) = (DigitColor)color;      \
        ++src;                                                                 \
        ++dst;                                                                 \
        uv_offset += sizeof(float);                                            \
        vertex_offset += sizeof(SpriteVertex);                                 \
        ++i;                                                                   \
    } while (i < 4)

#pragma opt_loop_invariants off
#pragma opt_strength_reduction off
#pragma opt_propagation off
void draw_player_digits(int value, unsigned color)
{
    DigitPositions right, left;
    SpriteVertex vertices[4];
    DigitUVs u, v;
    int i, digit, bias, tens;
    /* the left digit's row divides by columns. opt_propagation off keeps
     * CodeWarrior from replacing it by DIGIT_COLUMNS, the value it holds */
    int columns = DIGIT_COLUMNS;
    Vec3 *src;
    SpriteVertex *dst;
    unsigned uv_offset, vertex_offset;
    float du, dv;

    COPY_TABLE(right, DigitPositions, player_digit_right);
    COPY_TABLE(left, DigitPositions, player_digit_left);
    COPY_TABLE(u, DigitUVs, player_digit_u);
    COPY_TABLE(v, DigitUVs, player_digit_v);

    njSetTextureNumG(PLAYER_DIGIT_TEXTURE);
    digit = value % 10;
    i = 0;
    if (i < 4) {
        src = vec_at(right.points, i);
        dst = MOTION_KEY(SpriteVertex, vertices, i, sizeof(float) * 2);
        uv_offset = 0;
        vertex_offset = 0;
        du = (digit % DIGIT_COLUMNS) * DIGIT_CELL_U;
        dv = (digit / DIGIT_COLUMNS) * RIGHT_DIGIT_CELL_V;
        FILL_DIGIT(src, dst, uv_offset, vertex_offset);
    }
    njDrawTexture3DEx(vertices, 4, 1);

    /* a right digit in cell 9 shows 0, and carries into the left */
    if (digit == 9) {
        bias = 1;
        tens = bias;
    } else {
        tens = 0;
    }
    tens += value / 10;
    if (tens > 0) {
        Vec3 *left_src;
        SpriteVertex *left_dst;
        unsigned left_uv_offset, left_vertex_offset;
        i = 0;
        if (i < 4) {
            left_src = vec_at(left.points, i);
            left_dst = MOTION_KEY(SpriteVertex, vertices, i, sizeof(float) * 2);
            left_uv_offset = 0;
            left_vertex_offset = 0;
            bias = -1;
            du = ((tens + bias) % DIGIT_COLUMNS) * DIGIT_CELL_U;
            --tens;
            dv = (tens / columns) * LEFT_DIGIT_CELL_V;
            FILL_DIGIT(left_src, left_dst, left_uv_offset, left_vertex_offset);
        }
        njDrawTexture3DEx(vertices, 4, 1);
    }
}
