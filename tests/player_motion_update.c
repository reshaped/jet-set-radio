#include <assert.h>
#include <string.h>
#include "player/player.h"
#include "player/player_sound.h"
#include "motion/angles.h"
#include "motion/bake.h"
#include "motion/mix.h"
#include "collision/model.h"
#include "timing.h"

void update_player_motion(Player *);

unsigned char player_frame_tracks[2][STRIDE_FRAMES];
unsigned char player_frame_tracks_alt[2][STRIDE_FRAMES];
unsigned char player_frame_track[STRIDE_FRAMES];

static Player skater;
static PlayerAction actions[32];
static Model models[4];
static TextureList textures[4];
static CollisionModel body, shapes[2];
static PlayerSound loops[2];
static Motion poses[6], clips[CLIP_COUNT];
static ShortAngles rotation;
static MotionTrack tracks;
static int mode_seen, speed_pose, lean_pose, footfalls, attackers,
    spray_finished;
static int starts[2], stops[2], matrix_step, mix_count, layer_count;
static int previous_copies, overlay_copies;
static float last_speed;
static struct {
    Motion *out, *a, *b;
    float weight;
} mixes[5];
static struct {
    Motion *out, *clip;
    float frame;
} layers[3];

PlayerAction *player_action(Player *p, int index)
{
    assert(p == &skater && index >= 0 && index < 32);
    return &actions[index];
}

Motion *player_motion(Player *p, int index)
{
    assert(p == &skater && index >= 0 && index < CLIP_COUNT);
    return &clips[index];
}

int player_motion_clamp(int id)
{
    return id == CLIP_HIT_TRAIL;
}
int count_player_attackers(Player *p)
{
    assert(p == &skater);
    return attackers;
}
void play_player_surface(Player *p)
{
    assert(p == &skater);
    ++footfalls;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    if (motion == &clips[CLIP_SKATE_SLOW]) {
        assert(frame == &skater.motion_frame && !clamp);
        last_speed = speed;
    } else if (motion == &clips[CLIP_SPRAY_FORWARD]) {
        assert(frame == &skater.spray_frame && speed == 1 && clamp);
    } else if (motion == &clips[CLIP_HELD]) {
        assert(frame == &skater.extra_frame && speed == 1 && !clamp);
    } else {
        assert(motion == &clips[skater.overlay_motion]);
        assert(frame == &skater.overlay_frame && speed == 1);
        assert(clamp == player_motion_clamp(skater.overlay_motion));
    }
    *frame += speed;
    return motion == &clips[CLIP_SPRAY_FORWARD] && spray_finished;
}

int copy_motion_frame(Model *model, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(model == skater.model && !frame && !index &&
           src == skater.current_pose);
    if (out == skater.previous_pose) {
        ++previous_copies;
    } else {
        assert(out == skater.overlay_pose);
        ++overlay_copies;
    }
    return 1;
}

int bake_mix(Model *model, Motion *out, int frame, Motion *a, float fa,
             Motion *b, float fb, float weight)
{
    assert(model == skater.model && !frame && !fa && !fb && mix_count < 5);
    mixes[mix_count].out = out;
    mixes[mix_count].a = a;
    mixes[mix_count].b = b;
    mixes[mix_count++].weight = weight;
    return 1;
}

int bake_layers(Model *model, Motion *out, int frame, Motion *base, float time,
                Motion *clip, float when)
{
    assert(model == skater.model && !frame && out == base && !time &&
           layer_count < 3);
    layers[layer_count].out = out;
    layers[layer_count].clip = clip;
    layers[layer_count++].frame = when;
    return 1;
}

static void step(Player *p, int mode)
{
    assert(p == &skater && !p->motion_done);
    assert(!p->motion_progress && !p->inverse_motion_frames);
    mode_seen = mode;
}

void step_action_pose(Player *p)
{
    step(p, POSE_PLAY);
}
void step_slope_pose(Player *p)
{
    step(p, POSE_SLOPE);
}
void step_stance_pose(Player *p)
{
    step(p, POSE_STANCE);
}
void step_coast_steep_pose(Player *p)
{
    step(p, POSE_COAST_STEEP);
}
void step_transition_pose(Player *p)
{
    step(p, POSE_TRANSITION);
}
void step_clamped_pose(Player *p)
{
    step(p, POSE_CLAMPED);
}
void step_turn_pose(Player *p)
{
    step(p, POSE_SURFACE_TURN);
    ++p->motion_frame;
}
void step_surface_stride_pose(Player *p)
{
    step(p, POSE_SURFACE_STRIDE);
    ++p->motion_frame;
}
void build_skate_pose(Player *p)
{
    assert(p == &skater);
    ++speed_pose;
}
void build_sprint_pose(Player *p)
{
    assert(p == &skater && speed_pose > lean_pose);
    ++lean_pose;
}

int angle_delta(int from, int to)
{
    return to - from;
}
int approach_angle(int from, int to, int limit)
{
    assert(limit >= 0);
    if (to - from > limit) {
        return from + limit;
    }
    if (from - to > limit) {
        return from - limit;
    }
    return to;
}

int njPushMatrixEx(void)
{
    assert(!matrix_step);
    matrix_step = 1;
    return 1;
}
void njTranslateEx(Vec3 *v)
{
    assert(matrix_step == 1 && v == &skater.position);
    ++matrix_step;
}
void rotate_x(int angle)
{
    assert(matrix_step == 2 && angle == skater.body_angles.x);
    ++matrix_step;
}
void rotate_z(int angle)
{
    assert(matrix_step == 3 && angle == skater.body_angles.z);
    ++matrix_step;
}
void rotate_y(int angle)
{
    assert(matrix_step == 4 && angle == skater.body_angles.y + ANGLE_HALF_TURN);
    ++matrix_step;
}
void njGetMatrix(float m[4][4])
{
    assert(matrix_step == 5 && m == skater.task.matrix &&
           (skater.task.flags & TASK_MATRIX));
    m[0][0] = 1;
    ++matrix_step;
}
int njPopMatrixEx(void)
{
    assert(matrix_step == 6);
    matrix_step = 0;
    return 1;
}

PlayerSound *start_grind_loop(Player *p)
{
    assert(p == &skater);
    ++starts[0];
    return &loops[0];
}
PlayerSound *start_spray_loop(Player *p)
{
    assert(p == &skater);
    ++starts[1];
    return &loops[1];
}
void delete_task(Task *t)
{
    assert(t == &loops[0].task || t == &loops[1].task);
    ++stops[t == &loops[1].task];
}

static void reset(int id, int mode)
{
    int i;
    memset(&skater, 0, sizeof(skater));
    memset(actions, 0, sizeof(actions));
    memset(&rotation, 0, sizeof(rotation));
    skater.motion = skater.previous_action = id;
    actions[id].mode = mode;
    actions[id].speed = 1;
    actions[id].blend_step = 1;
    skater.blend_step = 1;
    skater.action_pose = &poses[0];
    skater.previous_pose = &poses[1];
    skater.current_pose = &poses[2];
    skater.overlay_pose = &poses[3];
    skater.extra_poses[1] = &poses[4];
    skater.extra_poses[2] = &poses[5];
    skater.previous_pose->tracks = &tracks;
    tracks.rotations = &rotation;
    skater.collision_model = &body;
    for (i = 0; i < 2; ++i) {
        skater.model_sets[i] = &models[i];
        skater.far_model_sets[i] = &models[i + 2];
        skater.texture_sets[i] = &textures[i];
        skater.far_texture_sets[i] = &textures[i + 2];
        skater.collision_sets[i] = &shapes[i];
    }
    skater.model = skater.model_sets[0];
    skater.motion_progress = skater.inverse_motion_frames = 1;
    skater.motion_done = 1;
    mode_seen = -1;
    footfalls = attackers = spray_finished = speed_pose = lean_pose = 0;
    starts[0] = starts[1] = stops[0] = stops[1] = 0;
}

static void tick(void)
{
    int set;
    previous_copies = overlay_copies = mix_count = layer_count = 0;
    skater.task.matrix[0][0] = 0;
    update_player_motion(&skater);
    assert(skater.previous_action == skater.motion);
    assert(!matrix_step && skater.task.matrix[0][0] == 1);
    set = skater.view_action == PLAYER_VIEW_GRAFFITI || skater.spraying;
    assert(skater.model == &models[set] &&
           skater.far_model == &models[set + 2]);
    assert(skater.textures == &textures[set] &&
           skater.far_textures == &textures[set + 2]);
    assert(body.shape == &shapes[set]);
}

static void transitions(void)
{
    reset(ACTION_COAST, POSE_PLAY);
    skater.previous_action = ACTION_SKATE_RESET;
    skater.motion_frame = 8;
    skater.transition_phase = 3;
    skater.heading_grade = -8000;
    skater.angle_x = -25;
    skater.angle_z = 40;
    skater.angle = 100;
    skater.speed = 3;
    skater.acceleration = -0.5F;
    rotation.y = 40;
    actions[ACTION_SKATE_RESET].flags =
        ACTION_RESET_POSE_ON_EXIT | ACTION_ALT_TRICKS_ON_EXIT;
    actions[ACTION_COAST].flags =
        ACTION_REVERSE_SPEED | ACTION_NORMAL_TRICKS_ON_ENTER;
    actions[ACTION_COAST].blend_step = 0.25F;
    tick();
    assert(previous_copies == 1 && !overlay_copies);
    assert(!skater.transition_phase && !skater.motion_frame);
    assert(skater.angle == 140 && !rotation.y && skater.slope_pose_weight == 1);
    assert(skater.body_angles.x == -5 && skater.body_angles.z == 8);
    assert(skater.speed == -3 && skater.acceleration == 0.5F &&
           !skater.alternate_tricks);
    assert(mix_count == 1 && mixes[0].a == skater.previous_pose &&
           mixes[0].b == skater.action_pose);
    assert(mixes[0].weight == 0.25F && skater.blend_step == 0.5F);

    reset(ACTION_QUICK_TURN, POSE_SLOPE);
    skater.previous_action = ACTION_SKATE_RESET;
    actions[ACTION_SKATE_RESET].flags =
        ACTION_KEEP_FRAME | ACTION_RESET_POSE_ON_EXIT;
    skater.motion_frame = 8;
    rotation.y = 60;
    tick();
    assert(skater.motion_frame == 8 && rotation.y == 60 && !skater.angle);
    assert(mode_seen == POSE_SLOPE && mixes[0].a == skater.action_pose &&
           mixes[0].a == mixes[0].b);
}

static void skating(void)
{
    reset(ACTION_SPRINT, POSE_SPRINT);
    skater.previous_action = ACTION_SKATE;
    actions[ACTION_SPRINT].blend_step = 0.25F;
    skater.motion_weight = 0.5F;
    skater.motion_frame = 3;
    skater.lean = -2;
    player_frame_tracks[0][5] = player_frame_tracks[1][5] = 1;
    tick();
    assert(speed_pose == 1 && lean_pose == 1 &&
           last_speed == 2.0F * MOTION_STEP && footfalls == 1);
    assert(mix_count == 2 && mixes[0].out == skater.action_pose &&
           mixes[0].weight == 0.5F);
    assert(mixes[0].a == skater.extra_poses[1] &&
           mixes[0].b == skater.extra_poses[2]);
    assert(skater.motion_frame == 5 && skater.motion_weight > 0.5F &&
           skater.blend_step == 1);

    skater.motion = ACTION_SKATE;
    actions[ACTION_SKATE].mode = POSE_SKATE;
    skater.boost_timer = 1;
    tick();
    assert(last_speed == 1.3F * (float)MOTION_STEP &&
           skater.speed_pose_weight > 0 && footfalls == 1);

    reset(ACTION_IDLE, POSE_SURFACE_TURN);
    player_frame_tracks_alt[1][1] = 1;
    tick();
    assert(mode_seen == POSE_SURFACE_TURN && footfalls == 1);
    actions[ACTION_IDLE].mode = POSE_SURFACE_STRIDE;
    player_frame_track[2] = 1;
    tick();
    assert(mode_seen == POSE_SURFACE_STRIDE && footfalls == 2);
}

static void overlays(void)
{
    reset(ACTION_SKATE_RESET, POSE_PLAY);
    skater.action_motion_flags = PLAYER_MOTION_GRIND;
    skater.spraying = 1;
    skater.spray_motion = CLIP_SPRAY_FORWARD;
    skater.spray_frame = 4;
    skater.overlay_ticks = 1;
    skater.overlay_motion = CLIP_HIT_TRAIL;
    attackers = 1;
    tick();
    assert(layer_count == 3 && mix_count == 3);
    assert(!previous_copies && overlay_copies == 2);
    assert(layers[0].out == skater.current_pose &&
           layers[0].clip == &clips[CLIP_SPRAY_FORWARD]);
    assert(layers[0].frame == 4 && skater.spray_frame == 5);
    assert(layers[1].out == skater.overlay_pose &&
           layers[1].clip == &clips[CLIP_HIT_TRAIL]);
    assert(layers[2].out == skater.overlay_pose &&
           layers[2].clip == &clips[CLIP_HELD]);
    assert(layers[1].frame == 1 && layers[2].frame == 1 &&
           !skater.overlay_ticks);
    assert(mixes[1].weight == 1.0F / 6 && mixes[2].weight == 1.0F / 6);
    assert(skater.grind_loop_sound == &loops[0].task &&
           skater.spray_loop_sound == &loops[1].task);
    skater.overlay_locked = 1;
    tick();
    assert(!previous_copies && !overlay_copies);
    assert(!layer_count && skater.spray_frame == 5 && starts[0] == 1 &&
           starts[1] == 1);
    skater.overlay_locked = 0;
    spray_finished = 1;
    attackers = 0;
    skater.action_motion_flags = 0;
    tick();
    assert(layer_count == 1 && !skater.spraying && !skater.overlay_weight &&
           !skater.extra_weight);
    assert(!skater.grind_loop_sound && !skater.spray_loop_sound &&
           stops[0] == 1 && stops[1] == 1);
}

int main(void)
{
    int mode;
    for (mode = POSE_PLAY; mode <= POSE_SURFACE_STRIDE; ++mode) {
        /* POSE_SKATE and POSE_SPRINT build speed and lean poses instead of
         * calling a step function */
        if (mode == POSE_SKATE || mode == POSE_SPRINT) {
            continue;
        }
        reset(ACTION_IDLE, mode);
        tick();
        assert(mode_seen == mode);
    }
    transitions();
    skating();
    overlays();
    return 0;
}
