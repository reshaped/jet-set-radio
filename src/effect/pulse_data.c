#include "effect/pulse.h"
#include "collision/model.h"
#include "collision/bodies.h"

static BoundingSphere pulse_sphere = {{0.0F, 3.0F, 0.0F}, 3.0F};
CollisionModel pulse_model = {SHAPE_SPHERE,
                              29,
                              &pulse_sphere,
                              0,
                              {0},
                              {0},
                              {1.0F, 1.0F, 1.0F},
                              {0},
                              0,
                              0};
TaskCallback pulse_steps[PULSE_STEP_COUNT] = {grow_pulse, hold_pulse,
                                              shrink_pulse, finish_pulse};
