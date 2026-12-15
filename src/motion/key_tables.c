#include "motion/key_draw.h"

KeyRenderer key_renderers[KEY_TRACK_COUNT] = {
    draw_key_positions, draw_key_rotations, draw_key_scales};
VectorSampler position_samplers[KEY_SAMPLER_COUNT] = {linear_position,
                                                      spline_position};
RotationSampler rotation_samplers[KEY_SAMPLER_COUNT] = {linear_rotation,
                                                        spline_rotation};
VectorSampler scale_samplers[KEY_SAMPLER_COUNT] = {linear_scale, spline_scale};
KeyRenderer shadow_renderers[KEY_TRACK_COUNT] = {
    draw_shadow_positions, draw_shadow_rotations, draw_shadow_scales};
