#include <assert.h>
#include <math.h>
#include "player/player.h"
#include "motion/angles.h"

void player_apply_impulse(Player *player);

static int depth, yaw;

int njPushMatrixEx(void)
{
    assert(depth == 0);
    depth++;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth == 1);
    depth--;
    return 1;
}
void njUnitMatrix(float matrix[4][4])
{
    assert(!matrix && depth == 1);
    yaw = 0;
}
void rotate_x(int angle)
{
    assert(angle == 0);
}
void rotate_z(int angle)
{
    assert(angle == 0);
}
void rotate_y(int angle)
{
    yaw = (yaw + angle) & 0xffff;
}

/* the stub takes only quarter turns on flat ground and returns exact axes. a
 * velocity at right angles to the heading then has a dot product of exactly 0.
 * player_apply_impulse counts that as forward */
void transform_vector(Vec3 *v, Vec3 *out)
{
    static const int x[] = {0, 1, 0, -1};
    static const int z[] = {1, 0, -1, 0};
    assert(depth == 1 && v->x == 0 && v->y == 0 &&
           !(yaw & (ANGLE_QUARTER_TURN - 1)));
    out->x = v->z * x[yaw >> 14];
    out->y = 0;
    out->z = v->z * z[yaw >> 14];
}

void njAddVector(Vec3 *dst, Vec3 *src)
{
    dst->x += src->x;
    dst->y += src->y;
    dst->z += src->z;
}

float njInnerProduct(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

float normalize_vector(Vec3 *v)
{
    float length = sqrtf(njInnerProduct(v, v));
    if (length) {
        v->x /= length;
        v->y /= length;
        v->z /= length;
    }
    return length;
}

static void check(float speed, int heading, float impulse, int angle,
                  float expected)
{
    Player player = {0};
    HitStats stats = {0};
    stats.speed_limit = 6;
    player.stats = &stats;
    player.speed = speed;
    player.angle = heading;
    player.impulse_speed = impulse;
    player.impulse_angle = angle;
    player.impulse_decay = 1;
    player_apply_impulse(&player);
    assert(depth == 0 && player.speed == expected);
    assert(!player.impulse_decay && !player.impulse_angle &&
           !player.impulse_speed);
}

int main(void)
{
    check(2, 0, 3, 0, 5);
    check(2, 0, 3, ANGLE_HALF_TURN, -1);
    check(2, 0, 2, ANGLE_HALF_TURN, 0);
    check(0, 0, 4, ANGLE_QUARTER_TURN, 4);
    check(-3, ANGLE_QUARTER_TURN, 4, 0, -5);
    check(3, ANGLE_QUARTER_TURN, 5, ANGLE_QUARTER_TURN, 6);
    check(-3, ANGLE_QUARTER_TURN, 5, 3 * ANGLE_QUARTER_TURN, -6);
    return 0;
}
