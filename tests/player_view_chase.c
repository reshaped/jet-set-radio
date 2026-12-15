#include <assert.h>
#include <math.h>
#include "camera/view_commands.h"

void chase_player_view(PlayerView *, Player *);

/* chase_player_view's distances, which player_view_chase.c keeps private */
#define CHASE_NEAR 30
#define CHASE_REACH 43
#define CHASE_HEIGHT 18

static Vec3 origin;
static int step, transforms, pitch, bank;
static float heading_x, heading_z, local_height[2];

static void near_value(float value, float expected)
{
    assert(fabsf(value - expected) < 0.0001F);
}

float game_sqrt(float value)
{
    return sqrtf(value);
}

float njUnitVector(Vec3 *v)
{
    float length = sqrtf(v->x * v->x + v->z * v->z);
    assert(v->y == 0 && length > 0);
    v->x /= length;
    v->z /= length;
    return length;
}

int game_angle(float x, float z)
{
    heading_x = x;
    heading_z = z;
    return 1234;
}

int njPushMatrixEx(void)
{
    assert(step == 0);
    step = 1;
    return 1;
}

void translate(float x, float y, float z)
{
    assert(step == 1);
    origin = (Vec3){x, y, z};
    step = 2;
}

void rotate_x(int angle)
{
    assert(step == 2);
    pitch = angle;
    step = 3;
}

void rotate_z(int angle)
{
    assert(step == 3);
    bank = angle;
    step = 4;
}

/* the stub tilts the vertical offset by both rotations, as the matrix stack
 * would. the tilted point moves in X and Z too. chase_player_view must take
 * only the tilted point's Y */
void transform_point(Vec3 *v, Vec3 *out)
{
    const float radians = 6.28318530718F / 65536;
    float x = pitch * radians;
    float z = bank * radians;

    assert(step == 4 && transforms < 2);
    assert(v->x == 0 && v->z == 0);
    local_height[transforms++] = v->y;
    out->x = origin.x - v->y * sinf(z);
    out->y = origin.y + v->y * cosf(z) * cosf(x);
    out->z = origin.z + v->y * cosf(z) * sinf(x);
    step = 5;
}

int njPopMatrixEx(void)
{
    assert(step == 5);
    step = 0;
    return 1;
}

static void check_distance(float dx, float dz, float distance)
{
    Player player = {0};
    PlayerView view = {0};
    float length = sqrtf(dx * dx + dz * dz);
    float ux = dx / length, uz = dz / length;
    player.position = (Vec3){50, 6, -8};
    player.wall_height = 10;
    view.desired_position = (Vec3){50 + dx, 1000, -8 + dz};
    view.height_offset = -2;
    view.roll = 500;
    transforms = 0;
    chase_player_view(&view, &player);

    assert(transforms == 2 && !step);
    near_value(view.desired_position.x, 50 + ux * distance);
    near_value(view.desired_position.z, -8 + uz * distance);
    near_value(view.desired_target.x, 50 + ux * (distance - CHASE_REACH));
    near_value(view.desired_target.z, -8 + uz * (distance - CHASE_REACH));
    near_value(view.desired_position.y, 6 + CHASE_HEIGHT - 2);
    near_value(view.desired_target.y, 6 + VIEW_TARGET_HEIGHT);
    near_value(heading_x, CHASE_REACH * ux);
    near_value(heading_z, CHASE_REACH * uz);
    assert(view.angle == 1234 && view.fov == VIEW_CHASE_FOV &&
           view.roll == 500 - VIEW_ROLL_STEP);
}

static void check_height(float y, float target_height, float scale)
{
    Player player = {0};
    PlayerView view = {0};
    player.position = (Vec3){0, y, 0};
    player.wall_height = 7;
    if (scale < 1) {
        player.angle_x = 0x2000;
        player.angle_z = -0x2000;
    }
    view.desired_position.z = 40;
    view.height_offset = 3;
    view.roll = 0xffff;
    transforms = 0;
    chase_player_view(&view, &player);

    assert(transforms == 2 && !step && pitch == player.angle_x &&
           bank == player.angle_z);
    assert(local_height[0] == CHASE_HEIGHT && local_height[1] == target_height);
    near_value(view.desired_position.y, 7 + scale * CHASE_HEIGHT + 3);
    near_value(view.desired_target.y, 7 + scale * target_height);
    near_value(view.desired_position.x, 0);
    near_value(view.desired_position.z, 40);
    near_value(view.desired_target.x, 0);
    near_value(view.desired_target.z, -3);
    assert(view.roll == 0);
}

int main(void)
{
    check_distance(3, 4, CHASE_NEAR);
    check_distance(-CHASE_NEAR, 0, CHASE_NEAR);
    check_distance(24, -32, 40);
    check_distance(0, CHASE_REACH, CHASE_REACH);
    check_distance(-48, -64, CHASE_REACH);
    check_height(21, VIEW_TARGET_HEIGHT, 1);
    check_height(35, 28, 1);
    check_height(35, 28, 0.5F);
    return 0;
}
