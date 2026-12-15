#include "motion/walkers.h"
#include "motion/projected.h"
#include "motion/shadow.h"

MeshRenderer mesh_renderers[MESH_MODE_COUNT] = {
    draw_toon_model,   njCnkEasyDrawModel, njCnkSimpleDrawModel,
    njCnkDrawModel,    njCnkModDrawModel,  draw_extruded_shadow,
    draw_rotated_mesh, draw_easy_offset,   draw_simple_offset,
    draw_visible_easy, draw_visible_simple};

/* a row of four for each setting of CHANNEL_SCALE, CHANNEL_QUATERNION and
 * CHANNEL_SHORT_ANGLES. CHANNEL_POSITION and CHANNEL_ROTATION count up along
 * a row */
int motion_formats[MOTION_INDEX_COUNT] = {
    /* clang-format off */
    MOTION_NO_FORMAT,  MOTION_ANGLES,     MOTION_ANGLES,     MOTION_ANGLES,
    MOTION_ANGLES,     MOTION_ANGLES,     MOTION_ANGLES,     MOTION_ANGLES,
    MOTION_QUATERNION, MOTION_QUATERNION, MOTION_NO_FORMAT,  MOTION_NO_FORMAT,
    MOTION_QUATERNION, MOTION_QUATERNION, MOTION_NO_FORMAT,  MOTION_NO_FORMAT,
    MOTION_SHORT,      MOTION_SHORT,      MOTION_NO_FORMAT,  MOTION_NO_FORMAT,
    MOTION_SHORT,      MOTION_SHORT,      MOTION_NO_FORMAT,  MOTION_NO_FORMAT,
    MOTION_NO_FORMAT,  MOTION_NO_FORMAT,  MOTION_NO_FORMAT,  MOTION_NO_FORMAT,
    MOTION_NO_FORMAT,  MOTION_NO_FORMAT,  MOTION_NO_FORMAT,  MOTION_NO_FORMAT
    /* clang-format on */
};

MotionRenderer motion_renderers[MOTION_FORMAT_COUNT] = {
    draw_motion_angles, draw_motion_quaternion, draw_motion_short_rotation};

PointWalker point_walkers[MOTION_FORMAT_COUNT] = {
    points_rotation, points_rotation, points_short_rotation};

PointWalker render_point_walkers[MOTION_FORMAT_COUNT] = {
    render_points_rotation, render_points_rotation,
    render_points_short_rotation};

DepthMeshRenderer depth_mesh_renderers[DEPTH_MODE_COUNT] = {
    draw_toon_depth, draw_easy_depth, draw_simple_depth, draw_full_depth};

DepthRenderer depth_renderers[MOTION_FORMAT_COUNT] = {
    draw_depth_motion_angles, draw_depth_motion_quaternion,
    draw_depth_motion_short_rotation};

MatrixWalker matrix_walkers[MOTION_FORMAT_COUNT] = {
    matrices_rotation, matrices_rotation, matrices_short_rotation};
