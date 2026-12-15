#include <assert.h>
#include <math.h>
#include <string.h>
#include "camera/view_commands.h"
#include "motion/camera.h"
#include "effect/effect_camera.h"

void effect_player_view(PlayerView *, Player *);

/* effect_player_view's zoom range and field angles, which
 * player_view_effect.c keeps private */
#define ZOOM_NEAR 20
#define ZOOM_FAR 200
#define NEAR_FOV 0x4000
#define FAR_FOV 0x71c

static Player player;
static PlayerView view;
static Camera cameras[2];
static KeyMotion motions[2];
static EffectCamera keys[] = {{cameras, motions}, {cameras + 1, motions + 1}};
static EffectCamera *entries[] = {keys, keys + 1};
EffectCamera **effect_cameras = entries;

static Vec3 aim;
static int phase;
static float sampled_frame;

float game_sqrt(float x)
{
    return sqrtf(x);
}

static void check_point(Vec3 actual, Vec3 expected)
{
    assert(actual.x == expected.x && actual.y == expected.y &&
           actual.z == expected.z);
}

float njUnitVector(Vec3 *v)
{
    float d = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    assert(player.custom_camera && d > 0);
    aim = *v;
    v->x /= d;
    v->y /= d;
    v->z /= d;
    return d;
}

int njPushMatrixEx(void)
{
    assert(!player.custom_camera && phase == 0);
    phase = 1;
    return 1;
}

void njSetMatrix(float dest[4][4], float src[4][4])
{
    if (dest) {
        assert(phase == 1 && src == player.effect_matrix);
        memcpy(dest, src, sizeof(player.effect_matrix));
        phase = 2;
    } else {
        assert(phase == 2 && src != player.effect_matrix);
        assert(!memcmp(src, player.effect_matrix, 3 * sizeof(src[0])));
        assert(src[3][0] == player.position.x &&
               src[3][1] == player.position.y);
        assert(src[3][2] == player.position.z &&
               src[3][3] == player.effect_matrix[3][3]);
        phase = 3;
    }
}

void copy_player_camera(Camera *dest, Camera *source)
{
    assert(phase == 3 && source == &cameras[player.effect_camera]);
    *dest = *source;
    /* the real copy resets near_clip, far_clip, lx and ly to njInitCamera's
     * defaults */
    dest->near_clip = -1;
    dest->far_clip = -60000;
    dest->lx = (Vec3){1, 0, 0};
    dest->ly = (Vec3){0, 1, 0};
    phase = 4;
}

void sample_camera(Camera *camera, KeyMotion *motion, Camera *out, float frame)
{
    int id = player.effect_camera;
    assert(phase == 4 && motion == &motions[id] && out == &view.main);
    assert(camera != &cameras[id] && camera->angle == cameras[id].angle);
    assert(camera->near_clip == -1 && camera->far_clip == -60000);
    check_point(camera->lx, (Vec3){1, 0, 0});
    check_point(camera->ly, (Vec3){0, 1, 0});
    sampled_frame = frame;
    *out = *camera;
    out->position.z = frame;
    phase = 5;
}

int njPopMatrixEx(void)
{
    assert(phase == 5);
    phase = 0;
    return 1;
}

static void step(void)
{
    effect_player_view(&view, &player);
    assert(!phase && view.mode == VIEW_MODE_EFFECT &&
           view.effect_camera == player.effect_camera);
    check_point(view.position, view.main.position);
    check_point(view.desired_position, view.main.position);
    check_point(view.target, player.upper_position);
    check_point(view.desired_target, player.upper_position);
}

static void custom(void)
{
    static const float distances[] = {10, ZOOM_NEAR, ZOOM_FAR, 250, 110};
    static const int angles[] = {NEAR_FOV, NEAR_FOV, FAR_FOV, FAR_FOV, 9102};
    unsigned i;

    player.custom_camera = 1;
    player.camera_duration = 1.0F / 15;
    player.camera_fov = 3201;
    player.camera_position = (Vec3){10, -4, 8};
    for (i = 0; i < 5; ++i) {
        player.effect_camera = i & 1;
        player.camera_target = (Vec3){10 + distances[i], 20, 8};
        view.mode_frame = 6;
        view.main.roll = 15;
        step();
        assert(view.mode_frame == 0 && view.main.roll == 0);
        assert(view.initial_fov == angles[i] && view.main.angle == angles[i]);
        assert(view.final_fov == 3201 && view.effect_weight == 0.5F);
        check_point(view.position, player.camera_position);
        check_point(aim, (Vec3){distances[i], 24, 0});
    }

    /* with the same camera, the effect keeps the endpoints and field angles it
     * saved. its aim still moves toward the upper body's current position */
    player.camera_position.x = -100;
    player.camera_target.y = 900;
    player.camera_fov = 200;
    player.upper_position = (Vec3){100, 40, 28};
    step();
    assert(view.position.x == 10 && view.main.angle == 6152 &&
           view.effect_weight == 1);
    check_point(aim, (Vec3){100, 34, 10});
    assert(fabsf(view.main.direction.y - 34.0F / sqrtf(11256)) < 0.00001F);
    step();
    assert(view.main.angle == 3201 && view.effect_weight == 1);
    check_point(aim, (Vec3){90, 44, 20});
}

static void sampled(void)
{
    unsigned i, j;
    player.custom_camera = 0;
    player.position = (Vec3){3, 4, -5};
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            player.effect_matrix[i][j] = 4 * i + j;
        }
    }
    cameras[0] = cameras[1] = (Camera){
        .near_clip = -10, .far_clip = -200, .lx = {0, 0, 1}, .ly = {1, 0, 0}};
    cameras[0].angle = 70;
    cameras[1].angle = 77;
    motions[0].frames = 1;
    motions[1].frames = 3;

    player.effect_camera = 1;
    step();
    assert(sampled_frame == 0 && view.mode_frame == 1 && view.main.angle == 77);
    step();
    assert(sampled_frame == 1 && view.mode_frame == 2 && view.position.z == 1);
    step();
    assert(sampled_frame == 2 && view.mode_frame == 2 && view.position.z == 2);
    view.mode = VIEW_MODE_RESET;
    step();
    assert(sampled_frame == 0 && view.mode_frame == 1);
    player.effect_camera = 0;
    step();
    assert(sampled_frame == 0 && view.mode_frame == 0 && view.main.angle == 70);
    assert(player.effect_matrix[3][0] == 12);
}

int main(void)
{
    custom();
    sampled();
    return 0;
}
