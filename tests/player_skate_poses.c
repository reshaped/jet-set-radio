#include <assert.h>
#include <string.h>
#include "player/player_pose.h"
#include "timing.h"

void step_slope_pose(Player *);
void build_skate_pose(Player *);
void build_sprint_pose(Player *);

static Model skater;
static Player player;
static PlayerAction action;
static Motion clips[62], action_pose, overlay_pose, extra[3];

typedef struct {
    Motion *out, *first, *second;
    float frame, other_frame, weight;
} Blend;

/* the extra_poses slot each builder writes */
#define SPEED_SLOT 1
#define LEAN_SLOT 2

static Blend calls[5];
static int count, advanced;

PlayerAction *player_action(Player *p, int id)
{
    assert(p == &player && id == player.motion);
    return &action;
}

Motion *player_motion(Player *p, int id)
{
    assert(p == &player && id >= 0 && id < 62);
    return &clips[id];
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(!count && !advanced && !clamp);
    assert(frame == &player.motion_frame && speed == action.speed);
    assert(motion ==
           &clips[player.alternate_tricks ? CLIP_COAST_ALT : CLIP_COAST_FLAT]);
    *frame += speed;
    ++advanced;
    return 0;
}

int copy_motion_frame(Model *model, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(model == &skater && !frame && count < 5);
    assert(index == (unsigned)player.motion_frame);
    calls[count++] = (Blend){out, src, 0, (float)index, 0, 0};
    return 1;
}

int bake_mix(Model *model, Motion *out, int frame, Motion *a, float fa,
             Motion *b, float fb, float weight)
{
    assert(model == &skater && !frame && count < 5);
    calls[count++] = (Blend){out, a, b, fa, fb, weight};
    return 1;
}

static void close_float(float a, float b)
{
    assert(a - b < 0.000001F && b - a < 0.000001F);
}

static void reset(void)
{
    int i;
    memset(&player, 0, sizeof(player));
    player.model = &skater;
    player.action_pose = &action_pose;
    player.overlay_pose = &overlay_pose;
    for (i = 0; i < 3; ++i) {
        player.extra_poses[i] = &extra[i];
    }
    player.motion = 4;
    player.action_motion = 27;
    player.action_motion_flags = 17;
    player.motion_frame = 2.75F;
    action.speed = 0.5F;
    count = advanced = 0;
}

static void expect_copy(int i, Motion *out, int clip)
{
    assert(i < count && calls[i].out == out && !calls[i].second);
    assert(calls[i].first == &clips[clip]);
}

static void expect_mix(int i, Motion *out, int a, int b, float weight)
{
    assert(i < count && calls[i].out == out);
    assert(calls[i].first == &clips[a] && calls[i].second == &clips[b]);
    assert(calls[i].frame == player.motion_frame &&
           calls[i].other_frame == player.motion_frame);
    close_float(calls[i].weight, weight);
}

static void slope(int angle, float from, float expected)
{
    reset();
    player.heading_grade = angle;
    player.slope_pose_weight = from;
    step_slope_pose(&player);
    assert(count == 1 && advanced == 1 && player.motion_frame == 3.25F);
    assert(!player.action_motion_flags && player.action_motion == 27);
    close_float(player.slope_pose_weight, expected);
    expect_mix(0, &action_pose, CLIP_COAST_FLAT, CLIP_COAST_STEEP, expected);
}

static void alternate(void)
{
    reset();
    player.alternate_tricks = 1;
    player.slope_pose_weight = 0.5F;
    step_slope_pose(&player);
    assert(count == 1 && advanced == 1 && !player.action_motion_flags);
    assert(player.slope_pose_weight == 0.5F && calls[0].frame == 3);
    expect_copy(0, &action_pose, CLIP_COAST_ALT);
    count = advanced = 0;
    player.speed_pose_weight = 1;
    build_skate_pose(&player);
    build_sprint_pose(&player);
    assert(count == 2 && !advanced && player.motion_frame == 3.25F);
    expect_copy(0, &extra[SPEED_SLOT], CLIP_SKATE_ALT);
    expect_copy(1, &extra[LEAN_SLOT], CLIP_SKATE_ALT);
    assert(player.action_motion == -1 &&
           player.action_motion_flags == PLAYER_MOTION_RIBBON);
}

static void skate(int slot, float speed, int low, int high, float weight,
                  float lean, float boost)
{
    Motion *out = &extra[slot];
    Blend *last;
    reset();
    player.speed = speed;
    player.lean = lean;
    player.speed_pose_weight = boost;
    if (slot == SPEED_SLOT) {
        build_skate_pose(&player);
    } else {
        build_sprint_pose(&player);
    }

    assert(!advanced && player.motion_frame == 2.75F);
    assert(count == 4 + (boost > 0));
    assert(player.action_motion == -1 &&
           player.action_motion_flags == PLAYER_MOTION_RIBBON);
    if (slot == LEAN_SLOT || speed >= (float)SPEED_KMH(20)) {
        expect_copy(0, &overlay_pose, CLIP_LEAN_NEGATIVE_FAST);
        expect_copy(1, &extra[0], CLIP_LEAN_POSITIVE_FAST);
    } else if (speed < (float)SPEED_KMH(10)) {
        expect_copy(0, &overlay_pose, CLIP_LEAN_NEGATIVE);
        expect_copy(1, &extra[0], CLIP_LEAN_POSITIVE);
    } else {
        expect_mix(0, &overlay_pose, CLIP_LEAN_NEGATIVE,
                   CLIP_LEAN_NEGATIVE_FAST, weight);
        expect_mix(1, &extra[0], CLIP_LEAN_POSITIVE, CLIP_LEAN_POSITIVE_FAST,
                   weight);
    }
    expect_mix(2, out, low, high, weight);
    if (boost > 0) {
        assert(calls[3].out == &extra[2] && calls[3].first == &extra[2]);
        assert(calls[3].second == &clips[CLIP_BOOST] &&
               calls[3].other_frame == player.motion_frame);
        assert(!calls[3].frame && calls[3].weight == boost);
    }
    last = &calls[count - 1];
    assert(last->out == out && last->first == out && !last->frame &&
           !last->other_frame);
    assert(last->second == (lean < 0 ? &overlay_pose : &extra[0]));
    close_float(last->weight, lean < 0 ? -lean : lean);
}

int main(void)
{
    slope(0, 0.08F, 0);
    slope(0, 0.75F, 0.69F);
    slope(COAST_SLOPE_LIMIT, 0.75F, 0.81F);
    slope(-8192, 0.92F, 1);
    slope(-3186, 0.5F, 3186 / (float)COAST_SLOPE_LIMIT);
    alternate();

    skate(SPEED_SLOT, -1, CLIP_SKATE_SLOW, CLIP_SKATE_SLOW, 0, 0, 0);
    skate(SPEED_SLOT, 0.46296296F, CLIP_SKATE_SLOW, CLIP_SKATE_MEDIUM, 0, -0.5F,
          0);
    skate(SPEED_SLOT, 0.69444444F, CLIP_SKATE_SLOW, CLIP_SKATE_MEDIUM, 0.5F,
          0.3F, 0.2F);
    skate(SPEED_SLOT, (float)SPEED_KMH(10), CLIP_SKATE_MEDIUM, CLIP_SKATE_FAST,
          0, 0, 0);
    skate(SPEED_SLOT, 1.38888889F, CLIP_SKATE_MEDIUM, CLIP_SKATE_FAST, 0.5F,
          -0.2F, 0.6F);
    skate(SPEED_SLOT, (float)SPEED_KMH(20), CLIP_SKATE_FAST, CLIP_SKATE_TOP, 0,
          0, 0);
    skate(SPEED_SLOT, 2.08333333F, CLIP_SKATE_FAST, CLIP_SKATE_TOP, 0.5F, 0.1F,
          1);
    skate(SPEED_SLOT, (float)SPEED_KMH(25), CLIP_SKATE_TOP, CLIP_SKATE_TOP, 0,
          1, 0);
    skate(LEAN_SLOT, 0, CLIP_SKATE_FAST, CLIP_SKATE_FAST, 0, 0, 0);
    skate(LEAN_SLOT, (float)SPEED_KMH(10), CLIP_SKATE_FAST, CLIP_SKATE_TOP, 0,
          -0.3F, 0.4F);
    skate(LEAN_SLOT, 1.62037037F, CLIP_SKATE_FAST, CLIP_SKATE_TOP, 0.5F, 0.25F,
          -0.1F);
    skate(LEAN_SLOT, (float)SPEED_KMH(25), CLIP_SKATE_TOP, CLIP_SKATE_TOP, 0,
          0.8F, 0.4F);
    return 0;
}
