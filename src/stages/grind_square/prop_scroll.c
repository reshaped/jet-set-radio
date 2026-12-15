#include "motion/uv.h"

/* De La reads stage6_prop_scroll from the stage archive */
#ifndef JGR_JP
static UvStep texture3_steps[4] = {
    {128.0F, 0.0F, 3, 0},
    {-128.0F, 128.0F, 3, 0},
    {128.0F, 0.0F, 3, 0},
    {-128.0F, -128.0F, 3, 0},
};

#define DOWN(ticks) {0.0F, 6.0F, ticks, 0}
#define FIVE DOWN(1), DOWN(1), DOWN(1), DOWN(1), DOWN(1)
#define JUMP(dv) {0.0F, dv, 4, 0}

static UvStep texture4_steps[41] = {
    DOWN(20),     FIVE,          DOWN(20),      FIVE,         DOWN(20),
    FIVE,         DOWN(1),       DOWN(1),       DOWN(30),     FIVE,
    FIVE,         FIVE,          JUMP(-216.0F), JUMP(216.0F), JUMP(-216.0F),
    JUMP(216.0F), JUMP(-216.0F),
};
static UvTrack tracks[2] = {
    {3, texture3_steps, 4, 0},
    {4, texture4_steps, 41, 0},
};
UvAnimation stage6_prop_scroll = {tracks, 2};
#endif

static Vec3 origin = {0};
Vec3 stage6_prop_joint_position = {0};
/* @bug no joint -1 ends the list, so motion_points reads past it */
static JointPoints joint = {0, 1, &origin, &stage6_prop_joint_position};
JointPoints *stage6_prop_joint = &joint;
Vec3 stage6_prop_sound_position = {0};
int stage6_prop_reserved[1] = {0};
