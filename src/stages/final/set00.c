#include "enemy/final/stagelast_set00.h"

/* joints 4 and 7 of set 00's model, where draw_set00_base draws set 04's and
 * set 06's models */
float stagelast_set00_joints[2][4][4];
JointMatrix stagelast_set00_targets[] = {
    {4, stagelast_set00_joints[0]}, {7, stagelast_set00_joints[1]}, {-1, 0}};
Vec3 stagelast_set00_position = {
#include "content/stagelast_set00_position.inc"
};
Vec3 stagelast_set00_offset = {
#include "content/stagelast_set00_offset.inc"
};
Set00TaskStep stagelast_set00_steps[] = {
    finish_set00_motion_0, finish_set00_motion_1, advance_set00_loop,
    finish_set00_variation, rewind_set00_motion};
