#include <assert.h>
#include <string.h>
#include "draw/matrix.h"

/* Keep the host matrix declarations above. Exercise the same registration
 * and motion paths as the Dreamcast build. */
#define DREAMCAST
#include "task/list.c"
#include "../engine/dc/motion.c"
#include "enemy/pedestrians/npc_draw.c"
#include "stages/spawn_command.c"

RootTask root_task;
static int midpoint, view;
static int samples, integer_draws, draw_mode;
static float sample_frame;
static int shadow_yaw;
int enemy_shadow_angle;
float npc_near, npc_inv_fade, npc_inv_range;
NinjaMaterial npc_route_shadow, npc_route_fade, npc_alt_route_fade;
TextureList *enemy_shared_extra_texture;
Model *enemy_shared_extra_model;

int port_is_midpoint(void)
{
    return midpoint;
}

void draw_player(Player *player)
{
}

void count_joints(Model *model, unsigned *count)
{
    ++*count;
}

int motion_matrices(Model *model, Motion *motion, float frame,
                    JointMatrix *joints)
{
    return 0;
}

int njPushMatrixEx(void)
{
    return 1;
}

int njPopMatrixEx(void)
{
    return 1;
}

void njUnitMatrix(NJS_MATRIX *matrix)
{
}

void njControl3D(unsigned flags)
{
}

void njSetConstantAttr(unsigned a, unsigned b)
{
}

void njSetConstantMaterial(NJS_ARGB *material)
{
}

int njSetTexture(TextureList *textures)
{
    return 0;
}

void njCnkEasyDrawObject(Model *model)
{
}

void rotate_y(int yaw)
{
    shadow_yaw = yaw;
}

float game_sqrt(float value)
{
    return value;
}

int npc_visibility(Task *task)
{
    NPC(task)->depth = midpoint ? 21 : 45;
    return view;
}

int draw_motion_frame(Model *model, Motion *motion, int frame, int mode)
{
    ++integer_draws;
    sample_frame = frame;
    draw_mode = mode;
    return 1;
}

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    assert(midpoint);
    ++samples;
    sample_frame = frame;
    draw_mode = mode;
    return 1;
}

static void pose_pair(RouteNpc *npc, unsigned a, unsigned b, float expected)
{
    Task *task = &npc->task;
    npc->frame = a;
    npc->flags = 0;
    npc->depth = 36;
    npc->yaw = 65530;
    task->flags = TASK_MATRIX;
    task->matrix[3][0] = 2;
    port_capture();
    npc->frame = b;
    npc->yaw = 8;
    task->matrix[3][0] = 8;
    port_midpoint();
    assert(task->matrix[3][0] == 5);
    midpoint = 1;
    view = NPC_VIEW_NONE;
    task->draw(task);
    assert(npc->depth == 36 && !npc->flags);
    samples = integer_draws = 0;
    view = NPC_VIEW_FULL;
    task->draw(task);
    assert(samples + integer_draws == 1 && sample_frame == expected);
    assert(npc->frame == b && npc->depth == 36 && !npc->flags);
    if (task->draw == draw_npc && expected != b) {
        assert(shadow_yaw == -1);
    }
    view = NPC_VIEW_FAR;
    task->draw(task);
    assert(draw_mode == MESH_EASY && sample_frame == expected);
    NpcCommand replay;
    init_npc_command(task, &replay.command);
    assert(replay.frame == b);
    midpoint = 0;
    port_restore();
    assert(task->matrix[3][0] == 8);
    samples = integer_draws = 0;
    view = NPC_VIEW_CLOSE;
    task->draw(task);
    assert(integer_draws == 1 && samples == 0 && sample_frame == b);
    assert(draw_mode == MESH_TOON && npc->depth == 45);
    view = NPC_VIEW_NONE;
    task->draw(task);
    assert(npc->flags & NPC_CULLED);
}

static void discontinuities(RouteNpc *npc)
{
    Task *task = &npc->task;
    Motion *motion = npc->motion;
    Motion alternate = *motion;
    npc->flags = 0;
    npc->frame = 1;
    task->flags |= TASK_NEW;
    port_capture();
    task->flags &= ~TASK_NEW;
    npc->frame = 2;
    port_midpoint();
    assert(!npc->sample.half);
    port_restore();

    port_capture();
    npc->frame = 3;
    motion->index++;
    port_midpoint();
    assert(!npc->sample.half);
    port_restore();
    motion->index--;

    npc->frame = 1;
    port_capture();
    npc->frame = 2;
    npc->motion = &alternate;
    port_midpoint();
    assert(!npc->sample.half);
    port_restore();

    npc->motion = motion;
    port_capture();
    npc->frame = 3;
    task->matrix[3][2] += CUT_DISTANCE;
    port_midpoint();
    assert(!npc->sample.half);
    port_restore();

    port_capture();
    npc->frame = 4;
    unlink_task(task);
    register_task(task);
    task_used[task->id] = 0;
    task->matrix[3][0] = 11;
    port_midpoint();
    assert(!npc->sample.half && task->matrix[3][0] == 11);
    port_restore();
    assert(task->matrix[3][0] == 11);
}

void draw_stage_spawn(SpawnTask *child)
{
}

static void hold_spawn(SpawnTask *spawn)
{
    float end = spawn->frame;
    port_midpoint();
    assert(!spawn->sample.half && spawn->frame == end);
    port_restore();
    assert(spawn->frame == end);
}

static void traffic_phase(void)
{
    Model car = {0}, other = {0};
    RotationTrack tracks[5] = {0};
    KeyMotion route = {tracks, 1200, CHANNEL_POSITION | CHANNEL_ROTATION, 2};
    KeyMotion alternate = route;
    SpawnTask spawn = {
        .state = SPAWN_PLAY, .model = &car, .motion = &route, .speed = 1};
    Task *task = &spawn.task;
    task->draw = (TaskCallback)draw_stage_spawn;
    task->id = TASK_STAGE_SPAWN_FIRST;
    task->flags = TASK_MATRIX;
    register_task(task);
    for (int i = 0; i < 2; ++i) {
        spawn.speed = i ? 1.2F : 1;
        spawn.frame = 27.75F;
        port_capture();
        float end = spawn.frame + spawn.speed;
        spawn.frame = end;
        port_midpoint();
        assert(spawn.sample.half && spawn.sample.frame == (27.75F + end) * .5F);
        assert(spawn.frame == end);
        SpawnCommand command = {0};
        init_spawn_command(&spawn, &command);
        assert(command.frame == end && command.motion == &route);
        port_restore();
        assert(!spawn.sample.half && spawn.frame == end);
    }

    spawn.speed = 1;
    spawn.frame = 1199;
    port_capture();
    spawn.frame = 0;
    hold_spawn(&spawn);

    task->flags |= TASK_NEW;
    port_capture();
    task->flags &= ~TASK_NEW;
    spawn.frame++;
    hold_spawn(&spawn);

    spawn.state = SPAWN_WAIT;
    port_capture();
    spawn.state = SPAWN_PLAY;
    spawn.frame++;
    hold_spawn(&spawn);

    port_capture();
    hold_spawn(&spawn);
    port_capture();
    spawn.frame += 9;
    hold_spawn(&spawn);

    port_capture();
    spawn.frame++;
    spawn.state = SPAWN_STOP;
    hold_spawn(&spawn);
    spawn.state = SPAWN_PLAY;

    port_capture();
    spawn.frame++;
    spawn.pulse = PULSE_EXPAND;
    hold_spawn(&spawn);
    spawn.pulse = PULSE_IDLE;

    port_capture();
    spawn.frame++;
    spawn.model = &other;
    hold_spawn(&spawn);

    port_capture();
    spawn.frame++;
    spawn.motion = &alternate;
    hold_spawn(&spawn);

    port_capture();
    spawn.frame++;
    alternate.frames = 990;
    hold_spawn(&spawn);

    port_capture();
    spawn.frame++;
    alternate.tracks = tracks + 1;
    hold_spawn(&spawn);

    port_capture();
    spawn.frame++;
    alternate.channels = CHANNEL_POSITION;
    hold_spawn(&spawn);
    alternate.channels = CHANNEL_POSITION | CHANNEL_ROTATION;

    port_capture();
    spawn.frame++;
    alternate.interpolation |= KEY_INTERPOLATION_MASK;
    hold_spawn(&spawn);
    alternate.interpolation = 2;

    port_capture();
    spawn.frame++;
    unlink_task(task);
    register_task(task);
    task_used[task->id] = 0;
    hold_spawn(&spawn);
    unlink_task(task);
}

static void draw_prop(Task *task)
{
}

static void active_skater(void)
{
    Vec3 position = {4, 8, 12};
    MotionTrack track = {.channels = CHANNEL_POSITION, .positions = &position};
    Motion pose = {CHANNEL_POSITION, 1, &track};
    Model model = {0};
    Player player = {.model = &model, .current_pose = &pose};
    Task prop = {.id = 7, .draw = draw_prop, .flags = TASK_MATRIX};
    player.task.id = TASK_PLAYER;
    player.task.draw = (TaskCallback)draw_player;
    player.task.flags = TASK_MATRIX;
    register_task(&prop);
    register_task(&player.task);
    port_capture();
    /* Removing an earlier registration moves the skater in the dense
     * list. Its previous transform and pose still belong to its slot. */
    unlink_task(&prop);
    position.z = 24;
    player.task.matrix[3][0] = 6;
    port_midpoint();
    assert(player.task.matrix[3][0] == 3);
    assert(player.current_pose->tracks->positions->z == 18);
    assert(position.z == 24);
    port_restore();
    assert(player.task.matrix[3][0] == 6);
    assert(player.current_pose == &pose);
    unlink_task(&player.task);
}

static void full_registry(void)
{
    static Task list[TASK_COUNT];
    memset(task_used, 0, sizeof task_used);
    for (int i = 0; i < TASK_COUNT; ++i) {
        list[i].flags = TASK_MATRIX;
        list[i].id = i;
        list[i].draw = draw_prop;
        register_task(&list[i]);
    }
    assert(port_task_count == TASK_COUNT);
    port_capture();
    for (int i = 0; i < TASK_COUNT; ++i) {
        list[i].matrix[3][0] = 8;
    }
    port_midpoint();
    for (int i = 0; i < TASK_COUNT; ++i) {
        assert(list[i].matrix[3][0] == 4);
    }
    port_restore();
    for (int i = 0; i < TASK_COUNT; ++i) {
        assert(list[i].matrix[3][0] == 8);
    }
    for (int i = 0; i < TASK_COUNT; i += 2) {
        unlink_task(&list[i]);
    }
    assert(port_task_count == TASK_COUNT / 2);
    for (unsigned i = 0; i < port_task_count; ++i) {
        assert(port_task_slots[i] % 2);
    }
    for (int i = 1; i < TASK_COUNT; i += 2) {
        unlink_task(&list[i]);
    }
    assert(!port_task_count);
}

int main(void)
{
    MotionTrack track = {0};
    Motion motion = {0, 6, &track};
    Model model = {0};
    RouteNpc npc = {.state = NPC_WALK, .model = &model, .motion = &motion};
    npc.task.id = 41;
    npc.task.draw = draw_npc;
    register_task(&npc.task);
    pose_pair(&npc, 2, 3, 2.5F);
    pose_pair(&npc, 5, 0, 5.5F);
    pose_pair(&npc, 1, 4, 4);
    pose_pair(&npc, 2, 2, 2);
    npc.state = NPC_REACT;
    pose_pair(&npc, 5, 0, 0);
    npc.task.draw = draw_alt_npc;
    pose_pair(&npc, 5, 0, 5.5F);
    discontinuities(&npc);
    unlink_task(&npc.task);
    traffic_phase();
    active_skater();
    full_registry();
    return 0;
}
