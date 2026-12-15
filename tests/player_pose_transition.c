#include "player/player_pose.h"
#include <assert.h>

void step_transition_pose(Player *);

typedef struct {
    int keys;
    int *iparam;
    float *fparam;
} Spline;

#define CURVE_POINTS 11

Vec3 player_ease_out[CURVE_POINTS], player_ease_in[CURVE_POINTS];

static Player player;
static Model model;
static Motion pose, clips[3];
static PlayerAction action;
static int clamp, reached_end, copied, flags[2], flag_count;
static float copied_frame, mixed_weight, spline_input;
static float *curve;

PlayerAction *player_action(Player *owner, int index)
{
    assert(owner == &player && index == 17);
    return &action;
}

Motion *player_motion(Player *owner, int index)
{
    assert(owner == &player && (index == 1 || index == 2));
    return &clips[index];
}

int player_motion_clamp(int index)
{
    assert(index == copied);
    return clamp;
}

unsigned player_motion_flags(int index)
{
    assert(flag_count < 2);
    flags[flag_count++] = index;
    return 0x100U + index;
}

int copy_motion_frame(Model *object, Motion *out, int frame, Motion *input,
                      unsigned index)
{
    assert(object == &model && out == &pose && frame == 0);
    copied = input - clips;
    copied_frame = (float)index;
    return 0;
}

int advance_motion(Motion *input, float *frame, float speed, int limit)
{
    assert(input == &clips[copied] && frame == &player.motion_frame);
    assert(speed == 0.5F && limit == clamp);
    *frame += speed;
    return reached_end;
}

void njBezierSpline(float *in, float *out, Spline *attr, float frame)
{
    assert(*attr->iparam == CURVE_POINTS);
    curve = in;
    spline_input = frame;
    *out = in == &player_ease_out[0].x ? 0.625F : 0.875F;
}

int bake_mix(Model *object, Motion *out, int frame, Motion *base,
             float base_frame, Motion *other, float other_frame, float weight)
{
    assert(object == &model && out == &pose && frame == 0);
    assert(base == &clips[1] && other == &clips[2]);
    assert(base_frame == 5.5F && other_frame == 0);
    mixed_weight = weight;
    return 0;
}

int main(void)
{
    player.model = &model;
    player.action_pose = &pose;
    player.motion = 17;
    player.motion_frame = 4;
    clips[1].frames = 8;
    action.motion = 1;
    action.next_motion = 2;
    action.speed = 0.5F;
    action.transition_step = 0.25F;

    step_transition_pose(&player);
    assert(copied == 1 && copied_frame == 4 && player.motion_frame == 4.5F);
    assert(player.transition_phase == POSE_FIRST &&
           player.motion_progress == 0.5F);
    assert(player.action_motion == 1 && player.action_motion_flags == 0x101);

    flag_count = 0;
    clamp = 1;
    step_transition_pose(&player);
    assert(copied_frame == 4 && player.motion_frame == 5);
    assert(player.transition_phase == POSE_FIRST && !player.motion_done);

    flag_count = 0;
    reached_end = 1;
    step_transition_pose(&player);
    assert(player.transition_phase == POSE_BLENDING &&
           player.transition_weight == 0.25F);
    assert(player.motion_frame == 0 && player.transition_frame == 5.5F);

    flag_count = 0;
    step_transition_pose(&player);
    assert(!curve && mixed_weight == 0.25F && player.transition_weight == 0.5F);
    assert(flag_count == 2 && flags[0] == 1 && flags[1] == 2);
    assert(player.action_motion == 2 && player.action_motion_flags == 0x102);

    action.transition = BLEND_EASE_OUT;
    flag_count = 0;
    step_transition_pose(&player);
    assert(curve == &player_ease_out[0].x && spline_input == 0.5F);
    assert(mixed_weight == 0.625F && player.transition_weight == 0.75F);

    action.transition = BLEND_EASE_IN;
    action.transition_step = 0.5F;
    flag_count = 0;
    step_transition_pose(&player);
    assert(curve == &player_ease_in[0].x && spline_input == 0.75F);
    assert(mixed_weight == 0.875F && player.transition_weight == 1);
    assert(player.transition_phase == POSE_NEXT && player.motion_frame == 0);

    flag_count = 0;
    clamp = 0;
    step_transition_pose(&player);
    assert(copied == 2 && copied_frame == 0 && !player.motion_done);
    assert(player.action_motion == 2 && player.motion_frame == 0.5F);
    flag_count = 0;
    clamp = 1;
    step_transition_pose(&player);
    assert(player.motion_done == 1 && player.motion_frame == 1);

    flag_count = 0;
    player.transition_phase = POSE_FIRST;
    player.motion_done = 0;
    action.next_motion = -1;
    step_transition_pose(&player);
    assert(player.motion_done == 1 && player.transition_phase == POSE_FIRST);
    assert(player.action_motion == 1 && player.action_motion_flags == 0x101);
    return 0;
}
