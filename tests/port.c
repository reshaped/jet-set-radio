/* host tests of engine/dc/. the frame tests drive port_frame as the main
 * loop does, with a fake timer and fake PowerVR statistics. a split tick
 * first draws a midpoint picture, halfway between the last tick and its own */
#ifdef NDEBUG
#error "the engine test requires assertions"
#endif
#define DC_ENGINE_SDK_TU
#include <math.h>
#include <shine/dc_hw.h>
#include <dc/render.h>
#include <dc/timing.h>
#include "port.h"
#include "meter.h"
#include "preferences.h"
#include "profile.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "sh4zam_splash.h"
#include <zam.h>
#include <sh4zam/shz_xmtrx.h>
#include "game.h"
#include "player/player.h"
#include "input/input.h"
#include "camera/view_commands.h"
#include "task/draw.h"
#include "hud/hud_meters.h"
#include "stages/group.h"
#include "stages/lights.h"
#include "stages/stage_cells.h"
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"
#include "../sdk/gcc/memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* HALF_SECOND_TICKS is half a second, rounded up to whole ticks. a meter
 * sample spans that many ticks of two blanks each. the first hold after three
 * late split ticks lasts as long */
#define HALF_SECOND_TICKS ((GAME_TICKS_PER_SECOND + 1) / 2)

static volatile ShineHwStats fake_hw_stats;
const volatile ShineHwStats *shine_hw_stats(void)
{
    return &fake_hw_stats;
}
unsigned ninja_list_words(unsigned list)
{
    assert(presentation.page == READOUT_TASKS);
    return (list + 1) * 256 + 128 * port_is_midpoint();
}
static HudTimer timer;
static int animation, light_steps, stage_draws, vehicle_draws[3];
static Task *spawn;
int cell_light_enabled;
Vec3 camera_light_direction, cell_direction;

void njCalcVector(NinjaMatrix *matrix, Vec3 *src, Vec3 *dst)
{
    assert(port_is_midpoint() && cell_light_enabled);
    assert(!matrix && src == &cell_direction);
    *dst = (Vec3){src->z, src->y, -src->x};
}

void step_cell_lighting(void)
{
    assert(!port_is_midpoint());
    assert(camera_light_direction.x == 0 && camera_light_direction.z == 1);
    ++light_steps;
}
static int camera_cut, camera_reused, look_up;

void draw_hud_timer(HudTimer *t)
{
    (void)t;
}
int hud_timer_countdown_active(void)
{
    const Task *task = tasks[TASK_HUD_TIMER];
    if (task && task->draw == (TaskCallback)draw_hud_timer) {
        const HudTimer *t = (const HudTimer *)task;
        return t->countdown && t->age < HUD_COUNTDOWN_END;
    }
    return 0;
}
int is_player_view_task(const Task *task)
{
    return task && task->draw == (TaskCallback)draw_player_view;
}
void draw_stage_group(Task *t)
{
    (void)t;
    port_step_lights();
    if (!port_is_midpoint()) {
        ++animation;
    } else if (cell_light_enabled) {
        assert(fabsf(camera_light_direction.x - 1) < .001F);
        assert(camera_light_direction.z == 0);
    }
    ++stage_draws;
}
void draw_patrol_car(PatrolCar *v)
{
    vehicle_draws[0]++;
    v->driver->enemy->flags++;
}
void draw_police_bike(PoliceBike *v)
{
    vehicle_draws[1]++;
    v->driver->enemy->flags++;
}
void draw_sedan(Sedan *v)
{
    vehicle_draws[2]++;
    v->driver->enemy->flags++;
}

Buttons buttons[4];
Triggers triggers[4];
unsigned _rnext;
Task *tasks[TASK_COUNT], *camera_task;
int task_used[TASK_COUNT], display_enabled = 1;
int queue_disabled, queue_busy, queue_paused;
int camera_area, camera_cell;
Command **queue_tail;
float view_tangent;

static PlayerView view;
static Task rider;
static unsigned clock_count, frame_start, update_cost, draw_cost, meter_cost;
static unsigned callback_cost, hit_cost;
static int hit_tick, after_restore;
Uint32 _nj_wait_vsync_in_, _nj_wait_vsync_out_;
static ShineHwCallback wait_callback;
static void *wait_callback_arg;
static unsigned captures, restores, printed;
static int no_wait, load_fixed;
static int flips, updates, draws, vsync_wait = 2, offscreen, submitted, reused;
static float rider_x[2], camera_x[2], basis[2], aspect, vertex, scale;
static float updated_x;
static unsigned seed[2];
static Command *history;

unsigned syTmrGetCount(void)
{
    /* Simulate work inside the midpoint and final flip callbacks. */
    if (timing_phase == TIMING_PREPARE) {
        clock_count += draws == 1 ? 30 : 60;
    }
    return clock_count;
}
int render_enabled(void)
{
    return offscreen;
}
void submit_frame(void)
{
    submitted++;
}
void begin_display(void)
{
}
void end_display(void)
{
}
void update_peripherals(void)
{
}
void njRenderStart(void)
{
}
void shine_hw_set_wait_callback(ShineHwCallback callback, void *argument)
{
    wait_callback = callback;
    wait_callback_arg = argument;
}

ShineHwFlip shine_hw_last_flip(void)
{
    assert(0);
    return (ShineHwFlip){0};
}

uint32_t ninja_last_flip_release(uint32_t start, uint32_t end)
{
    (void)start;
    return end - callback_cost;
}

void njFlipFrameBuffer(void)
{
    assert(draws == 1 && wait_callback);
    _nj_wait_vsync_in_ = clock_count;
    if (!no_wait) {
        wait_callback(wait_callback_arg);
        assert(rider.matrix[3][0] == updated_x);
        if (wait_callback) {
            assert(hit_cost && hit_tick < updates);
            wait_callback(wait_callback_arg);
            assert(hit_tick == updates && !wait_callback);
        }
        ++restores;
    }
    clock_count = _nj_wait_vsync_out_ =
        frame_start + BLANK_COUNTS + callback_cost;
    flips++;
}
void njSetWaitVsyncCount(int n)
{
    vsync_wait = n;
}
void readout_print(int x, int y, const char *s, unsigned color)
{
    (void)color;
    assert(x >= 0 && x + (int)strlen(s) * READOUT_ADVANCE <= 640 &&
           y + READOUT_HEIGHT <= 480);
    if (presentation.page == READOUT_FPS && y != 400) {
        assert(x == 528 && y == 108 && strstr(s, " FPS"));
    }
    if (y == 400 && strstr(s, " FPS ")) {
        assert(!strcmp(s, presentation.smooth ? ADAPTIVE_FPS " AUTO"
                                              : FIXED_FPS " FIXED"));
    }
    if (y == 108) {
        clock_count += meter_cost;
    }
    ++printed;
}
void draw_player_view(PlayerView *v)
{
    (void)v;
}
void setup_view_cone(Camera *c)
{
    (void)c;
    view_tangent = 3;
}
void njSetAspect(float a, float b)
{
    aspect = a;
    assert(b == 1);
}
void njSetCamera(Camera *c)
{
    (void)c;
    assert(aspect == 1);
}

void njDrawTexture(NJS_TEXTURE_VTX *v, Int n, Int t, Int flags)
{
    (void)t;
    (void)flags;
    assert(n == 4);
    vertex = v[0].x;
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float z, Uint32 flags)
{
    (void)n;
    (void)z;
    (void)flags;
    vertex = p->p[0].x;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int frame, Float z, Uint32 flags)
{
    (void)frame;
    (void)z;
    (void)flags;
    vertex = sprite->p.x;
    scale = sprite->sx;
}

/* the splash's layout, which sh4zam_splash.c keeps private */
#define SPLASH_ART_W 384U
#define SPLASH_TEX_W 512U
#define SPLASH_TEX_H 256U
#define SPLASH_SCALE 0.78125F
#define SPLASH_GLOBAL_INDEX 0x5348345aU

/* syMalloc's one block: the texture, and room to align it to 32 bytes */
_Alignas(32) static unsigned char splash_heap[SPLASH_TEX_W * SPLASH_TEX_H * 2U +
                                              64U];
static int splash_allocs, splash_loads, splash_releases, splash_cache_flushes;

void *syMalloc(unsigned size)
{
    assert(size <= sizeof splash_heap && splash_allocs == 0);
    splash_allocs++;
    return splash_heap;
}

void syFree(void *ptr)
{
    assert(ptr == splash_heap && splash_allocs == 1);
    splash_allocs--;
}

void syCacheOCWB(void *address, Uint32 size)
{
    assert(address != 0 && size == sh4zam_splash_texture_bytes());
    splash_cache_flushes++;
}

void njControl3D(Uint32 flag)
{
    (void)flag;
}

void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type, Sint32 width,
                      Sint32 height)
{
    assert(info && tex && type == RECTANGLE_RGB565 &&
           width == (Sint32)SPLASH_TEX_W && height == (Sint32)SPLASH_TEX_H);
    info->texaddr = tex;
}

void njSetTextureName(TextureName *texname, void *addr, unsigned globalIndex,
                      unsigned attr)
{
    assert(texname && addr && globalIndex == SPLASH_GLOBAL_INDEX &&
           attr == (TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX));
    texname->filename = addr;
}

int njLoadTexture(TextureList *texlist)
{
    assert(texlist && texlist->count == 1);
    splash_loads++;
    return 1;
}

int njReleaseTexture(TextureList *texlist)
{
    assert(texlist && texlist->count == 1);
    splash_releases++;
    return 1;
}

static void sprite_test(void)
{
    SpriteVertex v[4] = {{.x = 0}, {.x = 640}, {.x = 0}, {.x = 640}};
    SpritePoint points[4] = {{.x = 160}};
    Polygon2D polygon = {.points = points};
    TextureSprite sprite = {.x = 480, .sx = 2};
    wide_draw = 1;
    assert(wide_anchor == WIDE_MIDDLE);
    assert(port_screen_x(20) == 95 && port_screen_x(260) == 275);
    wide_anchor = WIDE_LEFT;
    assert(port_screen_x(0) == 0 && port_screen_x(20) == 15 &&
           port_screen_x(200) == 150);
    wide_anchor = WIDE_RIGHT;
    assert(port_screen_x(640) == 640 && port_screen_x(600) == 610 &&
           port_screen_x(450) == 497.5F);
    wide_anchor = WIDE_MIDDLE;
    port_camera(&view.current);
    port_cone(&view.current);
    assert(view_tangent == 4 && aspect == WIDE_X);
    vertex = -1;
    port_quad(v, 4, 0, 0);
    assert(vertex == 0);
    wide_anchor = WIDE_LEFT;
    port_quad(v, 4, 0, 0);
    assert(vertex == 0);
    v[1].x = 320;
    port_quad(v, 4, 0, 0);
    assert(vertex == 0 && v[0].x == 0);
    wide_anchor = WIDE_RIGHT;
    port_quad(v, 4, 0, 0);
    assert(vertex == 160 && v[0].x == 0);
    wide_anchor = WIDE_MIDDLE;
    port_quad(v, 4, 0, 0);
    assert(vertex == 80 && v[0].x == 0);
    port_polygon(&polygon, 4, 0, 0);
    assert(vertex == 200 && points[0].x == 160);
    wide_anchor = WIDE_LEFT;
    port_polygon(&polygon, 4, 0, 0);
    assert(vertex == 120 && points[0].x == 160);
    wide_anchor = WIDE_RIGHT;
    port_polygon(&polygon, 4, 0, 0);
    assert(vertex == 280 && points[0].x == 160);
    wide_anchor = WIDE_MIDDLE;
    /* a corner a pixel past an edge still reaches it. a polygon reaching both
     * edges is a cover and keeps full width. one reaching only the left edge
     * is squeezed */
    points[0].x = points[3].x = -1;
    points[1].x = points[2].x = 641;
    port_polygon(&polygon, 4, 0, 0);
    assert(vertex == -1);
    points[1].x = points[2].x = 0;
    port_polygon(&polygon, 4, 0, 0);
    assert(vertex == 79.25F && points[0].x == -1);
    port_sprite(&sprite, 0, 0, 0);
    assert(vertex == 440 && scale == 1.5F && sprite.sx == 2);
    wide_anchor = WIDE_LEFT;
    port_sprite(&sprite, 0, 0, 0);
    assert(vertex == 360 && scale == 1.5F && sprite.sx == 2);
    wide_anchor = WIDE_RIGHT;
    port_sprite(&sprite, 0, 0, 0);
    assert(vertex == 520 && scale == 1.5F && sprite.sx == 2);
    wide_anchor = WIDE_MIDDLE;
    wide_draw = 0;
    assert(port_screen_x(20) == 20 && port_screen_x(260) == 260);
    port_sprite(&sprite, 0, 0, 0);
    assert(vertex == 480 && scale == 2);
}

static void math_test(void)
{
    Vec3 v = {3, 4, 0}, zero = {0}, y = {0, 1, 0};
    Vec3 near = {.x = .125F}, far = {.x = .1875F};
    /* the squares of near and far lie either side of 0.025, below which
     * port_point_distance returns 0. port_distance has no such cutoff */
    assert(port_point_distance(&zero, &near) == 0);
    assert(fabsf(port_point_distance(&zero, &far) - .1875F) < .001F);
    assert(fabsf(port_distance(&zero, &near) - .125F) < .001F);
    assert(port_acos(0) > 16380 && port_acos(0) < 16388);
    assert(port_point_distance(&zero, &zero) == 0 &&
           fabsf(port_point_distance(&v, &zero) - 5) < .01F);
    assert(port_angle(0, 0) == ANGLE_QUARTER_TURN &&
           port_angle(0, -1) == ANGLE_HALF_TURN);
    assert(port_angle(1, 1) > 8000 && port_angle(1, 1) < 8400);
    assert(port_sin(16384) > .99F && port_cos(0) > .99F);
    assert(fabsf(port_tan(8192) - 1) < .01F);
    assert(fabsf(port_sqrt(25) - 5) < .01F);
    assert(port_sqrt(0) == 0 && port_sqrt(-1) == 0);
    assert(fabsf(port_inv_sqrt(4) - .5F) < .01F);
    assert(fabsf(port_inv_sqrt(-4) + .5F) < .01F);
    assert(port_inv_sqrt(0) == 0);
    assert(port_acos(1.0F) == 0 && port_acos(1.25F) == 0);
    assert(port_acos(-1.0F) > 32760 && port_acos(-1.25F) > 32760);
    assert(port_length(&zero) == 0 && port_length_sqr(&zero) == 0 &&
           port_unit(&zero) == 0);
    assert(zero.x == 0 && zero.y == 0 && zero.z == 0);
    Vec3 tiny = {0x1p-80F, 0, 0}, large = {0, -0x1p80F, 0};
    assert(fabsf(port_unit(&tiny) * 0x1p80F - 1) < .001F);
    assert(fabsf(tiny.x - 1) < .001F);
    assert(fabsf(port_unit(&large) * 0x1p-80F - 1) < .001F);
    assert(fabsf(large.y + 1) < .001F);
    assert(port_length_sqr(&v) == 25.0F);
    Vec3 sum = v;
    port_add(&sum, &y);
    assert(sum.x == 3 && sum.y == 5 && sum.z == 0);
    port_sub(&sum, &y);
    assert(sum.x == 3 && sum.y == 4 && sum.z == 0);
    assert(port_dot(&v, &y) == 4 &&
           fabsf(port_horizontal(&v, &zero) - 3) < .01F);
    assert(fabsf(port_distance(&v, &zero) - 5) < .01F);
    assert(fabsf(port_unit(&v) - 5) < .01F);
    assert(fabsf(port_outer(&v, &y, &v) - .6F) < .01F);
    port_cross(&v, &y, &v);
    assert(fabsf(v.x + .6F) < .01F);
}

static void direction_test(void)
{
    Angles angles = {0, ANGLE_QUARTER_TURN, 1234};
    Vec3 x = {1, 0, 0}, y = {0, 1, 0}, v = {0};
    ShortAngles a = {32760, 10, 0}, b = {-32760, 7, -32768};

    assert(angle_between_vectors(&v, &y) == 0);
    assert(fabsf((float)angle_between_vectors(&x, &y) - ANGLE_QUARTER_TURN) <=
           1);
    angles_to_vector(&angles, &v);
    assert(fabsf(v.x - 1) < .001F && fabsf(v.y) < .001F && fabsf(v.z) < .001F);
    angles.x = ANGLE_QUARTER_TURN;
    angles_to_vector(&angles, &v);
    assert(fabsf(v.y - 1) < .001F);
    assert(step_angle(65534, 1, 2) == 65536);
    assert(step_angle(65534, 1, 3) == 1);
    assert(step_angle(0, ANGLE_HALF_TURN, 4) == -4);
    interpolate_vector(&x, &x, &y, .25F);
    assert(x.x == .75F && x.y == .25F && x.z == 0);
    interpolate_short_angles(&angles, &a, &b, .5F);
    assert(angles.x == 32768 && angles.y == 9 && angles.z == -16384);
}

static void draw_rider(Task *t)
{
    rider_x[draws] = t->matrix[3][0];
    basis[draws] = t->matrix[0][0];
    /* the midpoint of a half turn about Y is a quarter turn. blending must
     * keep each picture's X and Z axes at unit length */
    for (int i = 0; i <= 2; i += 2) {
        float a = t->matrix[i][0], b = t->matrix[i][2];
        assert(fabsf(a * a + b * b - 1) < .001F);
    }
}

void draw_player(Player *p)
{
    (void)p;
}

void count_joints(Model *model, unsigned *n)
{
    for (; model; model = model->sibling) {
        ++*n;
        count_joints(model->child, n);
    }
}

/* the head joint the face model rides, which motion.c keeps private */
#define ATTACHMENT_JOINT 11

static int attachment_stack;

int njPushMatrixEx(void)
{
    assert(attachment_stack == 0);
    attachment_stack = 1;
    return 1;
}

void njUnitMatrix(NinjaMatrix *matrix)
{
    assert(attachment_stack == 1 && !matrix);
    attachment_stack = 2;
}

int motion_matrices(Model *model, Motion *motion, float frame,
                    JointMatrix *joints)
{
    assert(attachment_stack == 2 && model && frame == 0);
    assert(joints[0].joint == ATTACHMENT_JOINT && joints[1].joint == -1);
    joints[0].matrix[3][0] = motion->tracks[ATTACHMENT_JOINT].positions->x;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(attachment_stack == 2);
    attachment_stack = 0;
    return 1;
}

/* the face follows the head through the blended pose, and keeps its
 * expression frame. with no face motion, it keeps the update's head */
static void attachment_test(void)
{
    Model nodes[ATTACHMENT_JOINT + 1] = {0}, face = {0};
    Vec3 head = {0};
    MotionTrack tracks[ATTACHMENT_JOINT + 1] = {
        [ATTACHMENT_JOINT] = {CHANNEL_POSITION, &head, 0, 0}};
    Motion pose = {CHANNEL_POSITION, 1, tracks};
    Player p = {.model = nodes, .current_pose = &pose, .aux_model = &face};
    p.task.draw = (TaskCallback)draw_player;
    p.task.flags = TASK_MATRIX;
    tasks[3] = &p.task;
    for (int i = 0; i < ATTACHMENT_JOINT; ++i) {
        nodes[i].child = &nodes[i + 1];
    }

    port_capture();
    head.x = p.joint_matrix[3][0] = 4;
    p.aux_frame = 1;
    port_midpoint();
    assert(!attachment_stack && p.joint_matrix[3][0] == 2 && p.aux_frame == 1);
    port_restore();
    assert(p.current_pose == &pose && p.joint_matrix[3][0] == 4);

    port_capture();
    p.aux_motion = -1;
    head.x = p.joint_matrix[3][0] = 8;
    port_midpoint();
    assert(p.joint_matrix[3][0] == 8);
    port_restore();
    assert(p.joint_matrix[3][0] == 8);
    tasks[3] = 0;
}

static void pose_test(void)
{
    attachment_test();
    Model child = {0}, model = {.child = &child};
    Vec3 pos = {2, 4, 6}, size = {1, 1, 1};
    Angles angles = {0xff00, 3000, -10};
    ShortAngles packed = {32760, -60, 0};
    Quaternion quat = {1, 0, 0, 0};
    MotionTrack body[] = {{CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE,
                           &pos, &angles, &size},
                          {CHANNEL_SCALE, 0, 0, &size}};
    MotionTrack small[] = {{CHANNEL_SHORT_ANGLES, 0, &packed, 0}, {0}};
    MotionTrack spin[] = {{CHANNEL_QUATERNION, 0, &quat, 0}, {0}};
    Motion sources[] = {
        {CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE, 1, body},
        {CHANNEL_POSITION | CHANNEL_SCALE | CHANNEL_SHORT_ANGLES, 1, small},
        {CHANNEL_POSITION | CHANNEL_SCALE | CHANNEL_QUATERNION, 1, spin}};
    Player skaters[3] = {0};
    for (int i = 0; i < 3; ++i) {
        Player *p = &skaters[i];
        tasks[i + 3] = &p->task;
        p->task.draw = (TaskCallback)draw_player;
        p->task.flags = TASK_MATRIX;
        p->model = &model;
        p->current_pose = &sources[i];
    }
    port_capture();
    pos.x += 8;
    size.y += 2;
    angles = (Angles){0x100, 1000, -30};
    packed = (ShortAngles){-32760, 60, 10};
    quat = (Quaternion){-.7071068F, 0, 0, -.7071068F};
    body[1] = (MotionTrack){CHANNEL_POSITION, &pos, 0, 0};
    port_midpoint();
    assert(skaters[1].current_pose != &sources[1] &&
           skaters[2].current_pose != &sources[2]);
    MotionTrack *t = skaters[0].current_pose->tracks;
    assert(t != body && t->positions->x == 6 && t->scales->y == 2);
    Angles *a = t->rotations;
    assert(a->x == 0 && a->y == 2000 && a->z == -20);
    assert(t[1].channels == CHANNEL_POSITION && t[1].positions == &pos);
    ShortAngles *b = skaters[1].current_pose->tracks->rotations;
    assert(b->x == -32768 && !b->y && b->z == 5);
    Quaternion *q = skaters[2].current_pose->tracks->rotations;
    assert(fabsf(q->w - .92388F) < .001F && fabsf(q->z - .38268F) < .001F);
    assert(angles.x == 0x100 && packed.z == 10 && quat.z < 0);
    port_restore();
    for (int i = 0; i < 3; ++i) {
        assert(skaters[i].current_pose == &sources[i]);
    }
    /* a track whose rotation changes kind in the update has no earlier key
     * to blend with. the midpoint draws its new key */
    for (int i = 0; i < 2; ++i) {
        port_capture();
        body[0].channels ^= CHANNEL_SHORT_ANGLES;
        body[0].rotations = i ? (void *)&angles : (void *)&packed;
        port_midpoint();
        assert(skaters[0].current_pose->tracks[0].rotations ==
               body[0].rotations);
        port_restore();
    }
    /* a motion whose tracks, index or frame count changed in the update isn't
     * blended. each skater draws its own pose */
    port_capture();
    sources[0].tracks = small;
    sources[1].index = 7;
    sources[2].frames = 2;
    port_midpoint();
    for (int i = 0; i < 3; ++i) {
        assert(skaters[i].current_pose == &sources[i]);
    }
    port_restore();
    sources[0].tracks = body;
    sources[1].index = 21;
    sources[2].frames = 1;
    /* nor is a skater's pose after its model changes, its slot is released or
     * its pose is cleared. port_restore leaves a cleared pose cleared */
    port_capture();
    skaters[0].model = &child;
    task_used[4] = 1;
    skaters[2].current_pose = 0;
    port_midpoint();
    assert(skaters[0].current_pose == sources &&
           skaters[1].current_pose == &sources[1]);
    port_restore();
    assert(skaters[0].current_pose == sources && !skaters[2].current_pose);
    task_used[4] = 0;
    tasks[3] = tasks[4] = tasks[5] = 0;
}

/* the snapshot has room for a moving task in every one of the TASK_COUNT
 * slots */
static void full_registry_test(void)
{
    static Task props[TASK_COUNT];
    for (int i = 0; i < TASK_COUNT; ++i) {
        tasks[i] = &props[i];
        props[i].flags = TASK_MATRIX;
        props[i].draw = draw_rider;
        props[i].matrix[3][0] = i;
    }
    port_capture();
    for (int i = 0; i < TASK_COUNT; ++i) {
        props[i].matrix[3][0] += 8;
    }
    port_midpoint();
    for (int i = 0; i < TASK_COUNT; ++i) {
        assert(props[i].matrix[3][0] == i + 4);
    }
    port_restore();
    for (int i = 0; i < TASK_COUNT; ++i) {
        assert(props[i].matrix[3][0] == i + 8);
        tasks[i] = 0;
    }
}

static void turn_test(void)
{
    Task body = {.flags = TASK_MATRIX,
                 .draw = draw_rider,
                 .matrix = {{1}, {0, 1}, {0, 0, 1}, {0, 0, 0, 1}}};
    tasks[5] = &body;
    /* Even when the task stayed put, a draw cannot change the final pose. */
    float final[4][4];
    memcpy(final, body.matrix, sizeof final);
    port_capture();
    port_midpoint();
    assert(!memcmp(final, body.matrix, sizeof final));
    body.matrix[0][0] = body.matrix[3][0] = 42;
    port_restore();
    assert(!memcmp(final, body.matrix, sizeof final));

    /* A fixed basis and a tiny translation still move halfway. Preserve
     * the updated matrix's exact bits, including the fourth component. */
    const float step = 0x1p-26F;
    port_capture();
    body.matrix[3][1] = step;
    port_midpoint();
    assert(body.matrix[3][1] == step / 2);
    port_restore();
    assert(body.matrix[3][1] == step);
    port_capture();
    unsigned sign = 1U << 31;
    memcpy(&body.matrix[1][3], &sign, sizeof sign);
    memcpy(final, body.matrix, sizeof final);
    port_midpoint();
    port_restore();
    assert(!memcmp(final, body.matrix, sizeof final));

    port_capture();
    body.matrix[0][0] = body.matrix[1][1] = 0;
    body.matrix[0][1] = 1;
    body.matrix[1][0] = -1;
    body.matrix[3][0] = 8;
    port_midpoint();
    assert(body.matrix[3][0] == 4);
    assert(fabsf(body.matrix[0][0] - .7071F) < .001F);
    assert(fabsf(body.matrix[0][1] - .7071F) < .001F);
    assert(fabsf(body.matrix[1][0] + .7071F) < .001F);
    port_restore();
    assert(body.matrix[0][0] == 0 && body.matrix[0][1] == 1);
    assert(body.matrix[3][0] == 8);
    /* a mirrored or stretched basis is no rotation, so the midpoint draws the
     * new one. the position still moves halfway */
    port_capture();
    body.matrix[2][2] = -1;
    port_midpoint();
    assert(body.matrix[2][2] == -1);
    port_restore();
    body.matrix[2][2] = 1;
    port_capture();
    body.matrix[1][1] = .25F;
    port_midpoint();
    assert(body.matrix[1][1] == .25F);
    port_restore();
    body.matrix[1][1] = 0;
    port_capture();
    body.matrix[0][1] = 2;
    body.matrix[3][0] = 12;
    port_midpoint();
    assert(body.matrix[0][1] == 2 && body.matrix[3][0] == 10);
    port_restore();
    /* a task that moves CUT_DISTANCE or farther isn't blended */
    port_capture();
    body.matrix[3][0] += CUT_DISTANCE;
    port_midpoint();
    assert(body.matrix[3][0] == 132);
    port_restore();
    assert(body.matrix[3][0] == 132);
    /* port_restore skips a slot released during the midpoint draw. its
     * matrix may be a new task's */
    port_capture();
    body.matrix[3][0] = 140;
    port_midpoint();
    assert(body.matrix[3][0] == 136);
    task_used[5] = 1;
    body.matrix[3][0] = 5;
    port_restore();
    assert(body.matrix[3][0] == 5);
    task_used[5] = 0;
    tasks[5] = 0;
}

void check_collisions(void)
{
    assert(hit_cost && hit_tick < updates && rider.matrix[3][0] == updated_x);
    hit_tick = updates;
    after_restore += draws == 1;
    clock_count += hit_cost;
}

void update_game(void)
{
    ++updates;
    if (load_fixed) {
        presentation.smooth = 0;
    }
    if (spawn) {
        tasks[16] = spawn;
        spawn = 0;
    }
    task_used[TASK_CAMERA] = camera_reused;
    task_used[12] = task_used[14] = reused;
    view.current.position.x += camera_cut ? 200 : 10;
    view.current.direction =
        updates & 1 ? (Vec3){.6F, 0, .8F} : (Vec3){0, 0, 1};
    if (look_up) {
        view.current.direction = (Vec3){-.6F, .8F, 0};
    }
    rider.matrix[3][0] += 4;
    updated_x = rider.matrix[3][0];
    rider.matrix[0][0] = -1;
    rider.matrix[2][2] = -1;
    clock_count += update_cost;
#if SHINE_SCENERY
    if (hit_cost) {
        port_check_collisions();
    }
#endif
}

/* Two scenery trees, one modifier and an unrelated actor. The actor and
 * scenery projection peak on different pictures. */
static void draw_timed_scene(void)
{
    TimingPhase actor = timing_begin(TIMING_PROJECT);
    assert(actor == TIMING_OFF);
    clock_count += port_is_midpoint() ? 300 : 100;
    timing_end(actor);

    TimingPhase tree = timing_begin(TIMING_VISIBILITY);
    clock_count += 100;
    TimingPhase project = timing_begin(TIMING_PROJECT);
    clock_count += port_is_midpoint() ? 200 : 500;
    timing_end(project);
    TimingPhase materials = timing_begin(TIMING_MATERIALS);
    clock_count += 100;
    TimingPhase strips = timing_begin(TIMING_STRIPS);
    clock_count += 200;
    timing_end(strips);
    clock_count += 50;
    timing_end(materials);
    clock_count += 100;
    timing_end(tree);

    tree = timing_begin(TIMING_VISIBILITY);
    clock_count += 50;
    timing_end(tree);
    TimingPhase modifier = timing_begin(TIMING_MODIFIER);
    clock_count += 200;
    timing_end(modifier);
}

void draw_frame(void)
{
    assert(draws < 2);
    /* the midpoint view lies in a camera volume, so drawing it sets the
     * camera's area and cell. draw_midpoint must put the old ones back */
    if (port_is_midpoint()) {
        camera_area = 3;
        camera_cell = 15;
    } else {
        assert(!hit_cost || hit_tick == updates);
        assert(!wait_callback && rider.matrix[3][0] == updated_x);
    }
    clock_count += draw_cost;
    if (presentation.page == READOUT_PHASES) {
        draw_timed_scene();
    } else {
        assert(timing_phase == TIMING_OFF);
    }
    rider.draw(&rider);
    if (tasks[TASK_STAGE]) {
        tasks[TASK_STAGE]->draw(tasks[TASK_STAGE]);
    }
    for (int id = 14; id <= 16; ++id) {
        if (tasks[id]) {
            tasks[id]->draw(tasks[id]);
        }
    }
    assert(fabsf(port_length(&view.current.direction) - 1) < .001F);
    camera_x[draws] = view.current.position.x;
    seed[draws] = _rnext++;
    /* only the final picture records commands for the pause history */
    assert(queue_tail == (draws == 0 && vsync_wait == 1 ? 0 : &history));
    ++draws;
}

/* run one pass of the main loop. the flip of the last tick's final picture
 * ends that tick after the given number of blanks. that flip's wait runs any
 * capture callback. port_frame must then draw the given number of pictures,
 * and flip only a split tick's midpoint. a split tick waits one blank a
 * picture, and any other tick two */
static void step(int pictures, unsigned blanks)
{
    int before = updates;
    frame_start += BLANK_COUNTS * blanks;
    _nj_wait_vsync_in_ = clock_count;
    if (wait_callback && !no_wait) {
        wait_callback(wait_callback_arg);
        assert(!wait_callback);
        ++captures;
    }
    fake_hw_stats.blanks += blanks;
    fake_hw_stats.shown += draws;
    flips = draws = 0;
    printed = 0;
    clock_count = _nj_wait_vsync_out_ = frame_start + callback_cost;
    assert(!port_frame());
    assert(updates == before + 1 && draws == pictures);
    assert(!hit_cost || hit_tick == updates);
    assert(flips == (pictures == 2) && vsync_wait == (pictures == 2 ? 1 : 2));
    assert(!wide_draw && wide_anchor == WIDE_MIDDLE && queue_tail == &history);
}

/* Elastic 60 Hz pacing warms up in 1 tick (`WARMUP_TICKS = 1`). */
static void warmup(void)
{
    step(1, 2);
}

#if SHINE_SCENERY
static void hit_stage(Task *stage)
{
    (void)stage;
}

static void stage_change_test(void)
{
    Task stage = {.draw = hit_stage};
    tasks[TASK_STAGE] = &stage;
    /* Loading another stage can recycle both the task slot and address.
     * Start a fresh 1-tick warmup even if the player camera survives the load.
     */
    task_used[TASK_STAGE] = 1;
    step(1, 2);
    task_used[TASK_STAGE] = 0;
    assert(!presentation.hold_ticks);
    step(2, 2);
    tasks[TASK_STAGE] = NULL;
}

static void hit_overlap_test(void)
{
    Task stage = {.draw = hit_stage};
    Task player = {0};
    tasks[TASK_STAGE] = &stage;
    tasks[TASK_PLAYER] = &player;
    queue_paused = 1;
    step(1, 2);
    queue_paused = 0;
    draw_cost = BLANK_COUNTS - 3750;
    fake_hw_stats.ta_wait = 1000;
    fake_hw_stats.shown_render_time = BLANK_COUNTS - 500;
    update_cost = 2800;
    hit_cost = 200;
    /* A hardware transfer fault resets warmup for one tick (`RENDER ERROR`). */
    ++fake_hw_stats.ta_timeouts;
    warmup();
    assert(!after_restore);
    step(2, 2);
    assert(after_restore == 1);
    no_wait = 1;
    step(2, 2);
    no_wait = 0;
    assert(after_restore == 2);
    camera_cut = 1;
    step(1, 2);
    camera_cut = 0;
    assert(after_restore == 2);
    warmup();
    step(2, 2);
    assert(after_restore == 3);
    draw_cost = update_cost = hit_cost = 0;
    fake_hw_stats.ta_wait = fake_hw_stats.shown_render_time = 0;
    tasks[TASK_STAGE] = tasks[TASK_PLAYER] = NULL;
}
#endif

static void snapshot_test(void)
{
    queue_paused = 1;
    step(1, 2);
    queue_paused = 0;
    unsigned before = captures;
    warmup();
    assert(captures == before && wait_callback);
#if SHINE_SCENERY
    /* A render fault after capture cancels the split and warms up cleanly. */
    ++fake_hw_stats.ta_timeouts;
    step(1, 2);
#else
    step(2, 2);
#endif
    assert(captures == before + 1 && wait_callback);
    /* A camera change after the capture also cancels the split. */
    camera_reused = 1;
    step(1, 2);
    camera_reused = 0;
    assert(captures == before + 2 && !wait_callback);
    warmup();
    /* Neither flip waits. The first split needs a fresh snapshot and
     * must restore the rider before the final draw. */
    unsigned previous = restores;
    no_wait = 1;
    step(2, 2);
    no_wait = 0;
    assert(captures == before + 2 && restores == previous);
    assert(rider_x[0] == updated_x - 2 && rider_x[1] == updated_x);
    step(2, 2);
    assert(captures == before + 3 && restores == previous + 1);
    /* A save loaded during the update can also cancel the split. */
    load_fixed = 1;
    step(1, 2);
    assert(!presentation.smooth && !wait_callback);
    load_fixed = 0;
    presentation.smooth = 1;
    warmup();
    step(2, 2);
}

static void spike_recovery_test(void)
{
    /* An update lasting at least 1.5 vertical blanks skips one midpoint. The
     * next tick can split immediately. */
    update_cost = BLANK_COUNTS + BLANK_COUNTS / 2;
    step(1, 2);
    update_cost = 0;
    step(2, 2);
    for (int i = 0; i < GAME_TICKS_PER_SECOND; ++i) {
        step(2, 2);
    }
}

/* press the shortcut that turns the meter to its next page, and check the
 * page against mode. return the page's first sample, HALF_SECOND_TICKS ticks
 * later */
static const ReadoutSample *page(enum ReadoutPage mode, int pictures)
{
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_UP};
    step(pictures, 2);
    assert(presentation.page == mode && !buttons[0].pressed);
    assert(!meter_sample());
    assert(printed == (mode == READOUT_OFF ? 0U : (unsigned)pictures));
    assert(profile_enabled == (mode == READOUT_TASKS));
    for (int i = 0; i < HALF_SECOND_TICKS; ++i) {
        step(pictures, 2);
    }
    return meter_sample();
}

static void readout_pages_test(void)
{
    assert(page(READOUT_FPS, 2));
    /* L+R+LEFT is no shortcut, and reaches gameplay. */
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_LEFT};
    step(2, 2);
    assert(buttons[0].pressed == PAD_LEFT);
    assert(triggers[0].left == 255 && triggers[0].right == 255);
    for (int next = READOUT_TIMES; next < READOUT_COUNT; ++next) {
        triggers[0] = (Triggers){255, 255};
        buttons[0] = (Buttons){.pressed = PAD_B};
        step(2, 2);
        assert(buttons[0].pressed == PAD_B);
        assert(triggers[0].left == 255 && triggers[0].right == 255);
        assert(page(next, 2));
    }
    assert(!page(READOUT_OFF, 2));
}

static void meter_test(void)
{
    /* a flip that returns without waiting never runs the capture callback.
     * port_frame clears it before the midpoint's flip and arms it again after
     * the final picture */
    unsigned before = captures;
    no_wait = 1;
    step(2, 2);
    assert(before == captures);
    no_wait = 0;
    step(2, 2);
    assert(captures == before + 1);
    update_cost = 2000;
    draw_cost = 3400;
    fake_hw_stats.ta_wait = 1100;
    fake_hw_stats.shown_render_time = 5100;
    const ReadoutSample *sample = page(READOUT_FPS, 2);
    assert(printed == 2 && sample->fps == 2 * GAME_TICKS_PER_SECOND &&
           sample->tick_rate == GAME_TICKS_PER_SECOND);
    /* The vblank callback after each release belongs to the next picture.
     * WAIT ends at that release, so no part of the callback counts twice. */
    meter_cost = 120;
    callback_cost = 250;
    sample = page(READOUT_TIMES, 2);
    meter_cost = callback_cost = 0;
    assert(sample->smooth && sample->wide);
    assert(sample->ticks == HALF_SECOND_TICKS &&
           sample->splits == HALF_SECOND_TICKS && !sample->hold);
    assert(sample->update.mean == update_cost &&
           sample->draw.mean == draw_cost);
    assert(sample->other_cpu.mean == 370 && sample->other_cpu.peak == 370);
    assert(sample->cpu.peak == 5770 && sample->cpu.mean == 4770);
    assert(sample->busy.peak == 6870 && sample->busy.mean == 5870);
    assert(sample->wait.mean == BLANK_COUNTS - sample->busy.mean);
    assert(sample->wait.peak == BLANK_COUNTS - 4870);
    assert(sample->render.peak == 5100 && sample->ta.mean == 1100);
    assert(sample->late == 0);
#if SHINE_SCENERY
    /* STEP includes the scan during the flip. CPU and BUSY stop at
     * submission and transfer respectively. */
    Task stage = {.draw = hit_stage};
    Task player = {0};
    tasks[TASK_STAGE] = &stage;
    tasks[TASK_PLAYER] = &player;
    hit_cost = 200;
    for (int i = 0; i < 2 * HALF_SECOND_TICKS; ++i) {
        step(2, 2);
    }
    sample = meter_sample();
    assert(sample->update.mean == 2200 && sample->update.peak == 2200);
    assert(sample->cpu.mean == 4400 && sample->busy.mean == 5500);
    assert(!sample->other_cpu.mean && !sample->other_cpu.peak);
    /* Without a wait, the final picture pays for the entire scan. */
    no_wait = 1;
    for (int i = 0; i < 2 * HALF_SECOND_TICKS; ++i) {
        step(2, 2);
    }
    no_wait = 0;
    sample = meter_sample();
    assert(sample->update.mean == 2200 && sample->update.peak == 2200);
    assert(sample->cpu.mean == 4500 && sample->busy.mean == 5600);
    assert(!sample->other_cpu.mean && !sample->other_cpu.peak);
    hit_cost = 0;
    tasks[TASK_STAGE] = tasks[TASK_PLAYER] = NULL;
#endif
    /* toggling smooth starts a new meter sample. turning it back on splits a
     * tick only after the warmup */
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_DOWN};
    step(1, 2);
    assert(!presentation.smooth && !meter_sample());
    for (int i = 0; i < HALF_SECOND_TICKS; ++i) {
        step(1, 2);
    }
    sample = meter_sample();
    assert(!sample->smooth && sample->fps == GAME_TICKS_PER_SECOND &&
           !sample->splits);
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_DOWN};
    warmup();
    assert(presentation.smooth && !meter_sample());
    step(2, 2);
    /* Record the reason for each hold separately. The paused queue comes
     * first, then a slow update. */
    queue_paused = 1;
    for (int i = 0; i <= HALF_SECOND_TICKS; i++) {
        step(1, 2);
    }
    assert(!strcmp(meter_sample()->hold, "PAUSED"));
    queue_paused = 0;
    warmup();
    update_cost = BLANK_COUNTS + BLANK_COUNTS / 2;
    for (int i = 0; i < HALF_SECOND_TICKS; i++) {
        step(1, 2);
    }
    assert(!strcmp(meter_sample()->hold, "UPDATE"));
    assert(meter_sample()->fps == GAME_TICKS_PER_SECOND &&
           !meter_sample()->splits);
    draw_cost = update_cost = callback_cost = 0;
    fake_hw_stats.ta_wait = fake_hw_stats.shown_render_time = 0;
    assert(page(READOUT_CACHE, 2)->fps == 2 * GAME_TICKS_PER_SECOND);
    assert(page(READOUT_TASKS, 2)->tick_rate == GAME_TICKS_PER_SECOND);
    assert(meter_sample()->lists.opaque == 320);
    assert(meter_sample()->peak_lists.translucent == 896);
    assert(meter_sample()->lists.punch == 1344);
    assert(meter_sample()->peak_lists.opaque_modifier == 640);
    assert(meter_sample()->peak_lists.trans_modifier == 1152);
    update_cost = 700;
    fake_hw_stats.ta_wait = 300;
    fake_hw_stats.shown_render_time = 1900;
    const ReadoutPhases *p = &page(READOUT_PHASES, 2)->phases;
    unsigned n = (2 * HALF_SECOND_TICKS + 4) / 5;
    unsigned midpoints = (n + 1) / 2;
    unsigned finals = n / 2;
    assert(p->sampled == n && p->pictures == 2 * HALF_SECOND_TICKS);
    assert(p->visibility.mean == 250 && p->visibility.peak == 250);
    assert(p->project.mean == (200 * midpoints + 500 * finals) / n);
    assert(p->project.peak == 500 && p->materials.mean == 150);
    assert(p->strips.mean == 200 && p->modifier.mean == 200);
    assert(p->other_draw.mean == (300 * midpoints + 100 * finals) / n);
    assert(p->other_draw.peak == 300);
    assert(p->draw.mean == (1300 * midpoints + 1400 * finals) / n);
    assert(p->draw.peak == 1400);
    assert(p->cpu.mean == (2000 * midpoints + 1400 * finals) / n);
    assert(p->cpu.peak == 2000 && p->ta.mean == 300 && p->render.mean == 1900);
    assert(p->prepare.mean == (30 * midpoints + 60 * finals) / n);
    assert(p->prepare.peak == 60);
    update_cost = 0;
    fake_hw_stats.ta_wait = fake_hw_stats.shown_render_time = 0;
    assert(!page(READOUT_OFF, 2) && !printed);
    assert(timing_phase == TIMING_OFF);
}

static void frame_test(void)
{
    assert(!presentation.wide && !presentation.smooth &&
           presentation.page == READOUT_OFF);
    camera_task = tasks[TASK_CAMERA] = &view.task;
    view.task.draw = (TaskCallback)draw_player_view;
    view.current.direction.z = 1;
    queue_tail = &history;
    tasks[12] = &rider;
    rider.draw = draw_rider;
    rider.flags = TASK_MATRIX;
    rider.matrix[0][0] = rider.matrix[1][1] = rider.matrix[2][2] = 1;
    for (int i = 0; i < 4; ++i) {
        step(1, 2);
    }
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_DOWN | PAD_RIGHT};
    warmup();
    assert(presentation.smooth && presentation.wide);
    _rnext = 0;
    camera_area = 2;
    camera_cell = 7;
    view.current.position.x = rider.matrix[3][0] = 0;
    rider.matrix[0][0] = rider.matrix[1][1] = rider.matrix[2][2] = 1;
    step(2, 2);
    assert(rider_x[0] == 2 && rider_x[1] == 4 && camera_x[0] == 5 &&
           camera_x[1] == 10);
    assert(fabsf(basis[0]) < .001F && basis[1] == -1);
    assert(_rnext == 1 && seed[0] == seed[1]);
    assert(camera_area == 2 && camera_cell == 7);
    assert(captures == 1 && restores == 1);
    /* a task whose slot was released and taken again in the update isn't
     * blended */
    reused = 1;
    step(2, 2);
    assert(rider_x[0] == 8 && rider_x[1] == 8);
    reused = 0;
    /* only the final picture steps the stage's animation and fades. it alone
     * keeps the enemy flags a vehicle's draw sets. a vehicle spawned or reused
     * in the update is no different */
    StageGroupTask stage = {.group = 3, .buffer = &animation};
    stage.task.draw = draw_stage_group;
    tasks[TASK_STAGE] = &stage.task;
    EnemyTask enemies[3] = {0};
    VehicleDriver patrol_driver = {.enemy = enemies};
    VehicleDriver bike_driver = {.enemy = enemies + 1};
    VehicleDriver sedan_driver = {.enemy = enemies + 2};
    PatrolCar patrol_car = {.driver = &patrol_driver};
    PoliceBike police_bike = {.driver = &bike_driver};
    Sedan sedan = {.driver = &sedan_driver};
    patrol_car.task.draw = port_draw_patrol_car;
    police_bike.task.draw = port_draw_police_bike;
    sedan.task.draw = port_draw_sedan;
    patrol_car.task.flags = police_bike.task.flags = sedan.task.flags =
        TASK_MATRIX;
    tasks[14] = &patrol_car.task;
    tasks[15] = &police_bike.task;
    spawn = &sedan.task;
    cell_direction.z = 3;
    camera_light_direction.z = 1;
    for (int tick = 1; tick <= 2; ++tick) {
        cell_light_enabled = tick == 1;
        reused = tick == 2;
        step(2, 2);
        assert(animation == tick && light_steps == tick &&
               stage_draws == 2 * tick);
        for (int i = 0; i < 3; ++i) {
            assert(enemies[i].flags == (unsigned)tick &&
                   vehicle_draws[i] == 2 * tick);
        }
    }
    reused = 0;
    tasks[TASK_STAGE] = tasks[14] = tasks[15] = tasks[16] = 0;
    /* each hold below draws its tick once, and the split after it waits on
     * the warmup. a HUD countdown holds until its age reaches
     * HUD_COUNTDOWN_END */
    timer.countdown = 1;
    timer.task.draw = (TaskCallback)draw_hud_timer;
    tasks[TASK_HUD_TIMER] = &timer.task;
    step(1, 2);
    timer.age = HUD_COUNTDOWN_END;
    warmup();
    step(2, 2);
    camera_cut = 1;
    step(1, 2);
    camera_cut = 0;
    warmup();
    step(2, 2);
    /* the camera turns across straight up, so its midpoint view would be
     * vertical. stage culling needs a heading, so the tick draws once */
    view.current.direction = (Vec3){.6F, .8F, 0};
    look_up = 1;
    step(1, 2);
    look_up = 0;
    view.current.direction = (Vec3){0, 0, 1};
    warmup();
    step(2, 2);
    /* a camera released and replaced in the update can take the same slot
     * and address. task_used still shows the cut */
    camera_reused = 1;
    step(1, 2);
    camera_reused = 0;
    warmup();
    step(2, 2);
    queue_paused = 1;
    step(1, 2);
    queue_paused = 0;
    warmup();
    step(2, 2);
    offscreen = 1;
    step(1, 2);
    assert(submitted == 1);
    offscreen = 0;
    warmup();
    step(2, 2);
#if SHINE_SCENERY
    hit_overlap_test();
#endif
    snapshot_test();
    spike_recovery_test();
#if SHINE_SCENERY
    stage_change_test();
#endif
    meter_test();
    readout_pages_test();
    /* With the meter off, the game still sees left and both triggers. */
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_LEFT};
    step(2, 2);
    assert(buttons[0].pressed == PAD_LEFT && triggers[0].left == 255 &&
           !printed);
    triggers[0] = (Triggers){0};
    buttons[0] = (Buttons){0};
    /* Elastic 60 Hz pacing counts late split ticks (> 2 blanks) without
     * imposing a multi-second 30-FPS lockout. */
    unsigned late = presentation.late;
    step(2, 3);
    step(2, 2);
    step(2, 3);
    step(2, 3);
    assert(presentation.late == late + 3 && !presentation.hold_ticks);
    triggers[0] = (Triggers){255, 255};
    buttons[0].pressed = PAD_DOWN | PAD_RIGHT;
    step(1, 2);
    assert(!presentation.smooth && !presentation.wide &&
           !presentation.hold_ticks);
    assert(!buttons[0].pressed && !triggers[0].left);
    /* the game sees neither the shortcut's press nor its release. it sees the
     * other buttons, and the d-pad again once the shortcut ends */
    triggers[0] = (Triggers){0};
    buttons[0] = (Buttons){.held = PAD_A, .released = PAD_DOWN | PAD_RIGHT};
    step(1, 2);
    assert(buttons[0].held == PAD_A && !buttons[0].released);
    buttons[0] = (Buttons){.pressed = PAD_RIGHT};
    step(1, 2);
    assert(buttons[0].pressed == PAD_RIGHT && !presentation.wide);
    display_enabled = 0;
    step(0, 2);
    /* No flip took place while the display was disabled. Re-enabling display
     * warms up in 1 tick (`WARMUP_TICKS = 1`) and resumes 60 Hz splitting. */
    display_enabled = 1;
    triggers[0] = (Triggers){255, 255};
    buttons[0] = (Buttons){.pressed = PAD_DOWN};
    step(1, 200);
    step(2, 2);
}

static void memory_test(void)
{
    assert(zam_in_system_ram(0x0c000000U, 64));
    assert(zam_in_system_ram(0x8c000000U, 64));
    assert(zam_in_system_ram(0x8cffffc0U, 64));
    assert(!zam_in_system_ram(0x8cffffe0U, 64));
    assert(!zam_in_system_ram(0x8d000000U, 64));
    /* movca.l is safe only in cached system RAM, so zam_in_system_ram admits
     * nothing else. the same RAM through uncached P2 fails, as do the
     * PowerVR's registers and the store queues */
    assert(!zam_in_system_ram(0xac000000U, 64));
    assert(!zam_in_system_ram(0xa05f8000U, 64));
    assert(!zam_in_system_ram(0xe0000000U, 64));
    assert(!zam_in_system_ram(0x8c000000U, 0));
    assert(!zam_in_system_ram((uintptr_t)-16, 64));
}

static void splash_test(void)
{
    unsigned size = sh4zam_splash_texture_bytes();
    unsigned char small[8] = {0xa5, 0xa5, 0xa5, 0xa5, 0xa5, 0xa5, 0xa5, 0xa5};

    assert(size == SPLASH_TEX_W * SPLASH_TEX_H * 2U);
    assert(!sh4zam_splash_decode_rgb565(0, size));
    assert(!sh4zam_splash_decode_rgb565(small, sizeof small));
    for (unsigned i = 0; i < sizeof small; ++i) {
        assert(small[i] == 0xa5);
    }

    assert(sh4zam_splash_load());
    assert(splash_allocs == 0 && splash_loads == 1);
    unsigned non_zero = 0;
    for (unsigned y = 0; y < SPLASH_TEX_H; ++y) {
        for (unsigned x = 0; x < SPLASH_ART_W; ++x) {
            unsigned off = (y * SPLASH_TEX_W + x) * 2U;
            if (splash_heap[off] || splash_heap[off + 1]) {
                non_zero++;
            }
        }
        for (unsigned x = SPLASH_ART_W; x < SPLASH_TEX_W; ++x) {
            unsigned off = (y * SPLASH_TEX_W + x) * 2U;
            assert(splash_heap[off] == 0 && splash_heap[off + 1] == 0);
        }
    }
    assert(non_zero > 1000U);

    wide_draw = 0;
    sh4zam_splash_draw();
    assert(vertex == WIDE_MIDDLE && fabsf(scale - SPLASH_SCALE) < .0001F);
    wide_draw = 1;
    sh4zam_splash_draw();
    assert(vertex == WIDE_MIDDLE &&
           fabsf(scale - SPLASH_SCALE * WIDE_X) < .0001F);
    wide_draw = 0;

    sh4zam_splash_release();
    sh4zam_splash_release();
    assert(splash_releases == 1);
}

static void xmtrx_batch_test(void)
{
    float pts[5][4] = {
        {1.0F, 2.0F, 3.0F, 99.0F},   {-1.0F, 0.5F, 2.0F, 88.0F},
        {4.0F, -2.0F, 0.0F, 77.0F},  {0.0F, 0.0F, 0.0F, 66.0F},
        {1.5F, -1.5F, -2.5F, 55.0F},
    };
    float out[5][4] = {{0}};

    shz_xmtrx_init_translation(10, 20, 30);
    shz_xmtrx_scale(2, 3, 4);

    out[0][0] = 42.0F;
    zam_xmtrx_transform_points(&pts[0][0], sizeof pts[0], &out[0][0],
                               sizeof out[0], 0);
    assert(out[0][0] == 42.0F);
    zam_xmtrx_transform_vectors(&pts[0][0], sizeof pts[0], &out[0][0],
                                sizeof out[0], 0);
    assert(out[0][0] == 42.0F);

    /* a point transform writes x, y and z. it leaves the fourth float of each
     * output stride as it was */
    for (unsigned n = 1; n <= 5; ++n) {
        for (unsigned i = 0; i < 5; ++i) {
            out[i][3] = 123.0F + (float)i;
        }
        zam_xmtrx_transform_points(&pts[0][0], sizeof pts[0], &out[0][0],
                                   sizeof out[0], n);
        for (unsigned i = 0; i < n; ++i) {
            assert(fabsf(out[i][0] - (2.0F * pts[i][0] + 10.0F)) < 1e-5F);
            assert(fabsf(out[i][1] - (3.0F * pts[i][1] + 20.0F)) < 1e-5F);
            assert(fabsf(out[i][2] - (4.0F * pts[i][2] + 30.0F)) < 1e-5F);
            assert(out[i][3] == 123.0F + (float)i);
        }
    }

    /* in place, a vector transform skips the translation and leaves each
     * fourth float alone */
    float vecs[5][4];
    for (unsigned i = 0; i < 5; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            vecs[i][j] = pts[i][j];
        }
    }
    zam_xmtrx_transform_vectors(&vecs[0][0], sizeof vecs[0], &vecs[0][0],
                                sizeof vecs[0], 5);
    for (unsigned i = 0; i < 5; ++i) {
        assert(fabsf(vecs[i][0] - (2.0F * pts[i][0])) < 1e-5F);
        assert(fabsf(vecs[i][1] - (3.0F * pts[i][1])) < 1e-5F);
        assert(fabsf(vecs[i][2] - (4.0F * pts[i][2])) < 1e-5F);
        assert(vecs[i][3] == pts[i][3]);
    }
}

int main(void)
{
    sprite_test();
    math_test();
    direction_test();
    splash_test();
    xmtrx_batch_test();
    memory_test();
    pose_test();
    full_registry_test();
    turn_test();
    frame_test();
    puts("DC projection, SH4ZAM and frame tests passed");
    return 0;
}
