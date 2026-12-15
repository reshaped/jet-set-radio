#include <assert.h>
#include <string.h>
#include "motion/motion.h"
#include "draw/sprite_quad.h"

void draw_player_digits(int value, unsigned color);

Vec3 player_digit_right[4], player_digit_left[4];
float player_digit_u[4], player_digit_v[4];

static int selected, copies, draws;
static SpriteVertex quad[2][4];

int njSetTextureNumG(unsigned texture)
{
    assert(texture == 515 && !selected && !copies && !draws);
    selected++;
    /* draw_player_digits copies the four tables before it selects the
     * texture. clearing them here makes any later read fail the vertex
     * checks */
    memset(player_digit_right, 0, sizeof(player_digit_right));
    memset(player_digit_left, 0, sizeof(player_digit_left));
    memset(player_digit_u, 0, sizeof(player_digit_u));
    memset(player_digit_v, 0, sizeof(player_digit_v));
    return 0;
}

void njMemCopy(void *dst, const void *src, int size)
{
    assert(selected == 1 && copies / 4 == draws && copies < 8);
    assert(size == sizeof(Vec3));
    memcpy(dst, src, size);
    ++copies;
}

void njDrawTexture3DEx(SpriteVertex *v, int count, int trans)
{
    assert(selected == 1 && copies == (draws + 1) * 4);
    assert(draws < 2 && count == 4 && trans == 1);
    memcpy(quad[draws++], v, sizeof(quad[0]));
}

/* each cell indexes the digit sheet, four to a row. left_cell is -1 where no
 * left digit draws */
static void check(int value, int right_cell, int left_cell, unsigned color)
{
    int i, side;
    draws = copies = selected = 0;
    for (i = 0; i < 4; ++i) {
        Vec3 point = {(i & 1) * 3, (i / 2) * 6, i + 1};
        player_digit_right[i] = point;
        point.x -= 3;
        player_digit_left[i] = point;
        player_digit_u[i] = (i & 1) * 0.25F;
        player_digit_v[i] = (i / 2) * 0.32F;
    }
    draw_player_digits(value, color);
    assert(selected == 1 && draws == (left_cell < 0 ? 1 : 2) &&
           copies == draws * 4);
    for (side = 0; side < draws; ++side) {
        int cell = side ? left_cell : right_cell;
        float cell_u = (cell % 4) * 0.25F;
        float cell_v = (cell / 4) * (side ? 0.33F : 0.32F);
        for (i = 0; i < 4; ++i) {
            SpriteVertex *vertex = &quad[side][i];
            assert(vertex->x == ((i & 1) - side) * 3 &&
                   vertex->y == (i / 2) * 6 && vertex->z == i + 1);
            assert(vertex->u == cell_u + (i & 1) * 0.25F &&
                   vertex->v == cell_v + (i / 2) * 0.32F);
            assert(vertex->col == color);
        }
    }
}

int main(void)
{
    check(0, 0, -1, 0);
    check(4, 4, -1, 0xffc0c0c0);
    check(8, 8, -1, 0x12345678);
    check(9, 9, 0, 0x55667788);
    check(10, 0, 0, 0xffffffff);
    check(19, 9, 1, 0);
    check(48, 8, 3, 0xaabbccdd);
    check(49, 9, 4, 0x89abcdef);
    check(90, 0, 8, 0xff112233);
    check(99, 9, 9, 0x80000001);
    check(-1, -1, -1, 0x01020304);
    return 0;
}
