#include "collision/model.h"
#include "draw/material.h"
#include "collision/bodies.h"
#include "enemy/final/stagelast_trail_steps.h"

/* draw_trail sets this radius to 3, then to 3 times each drawn segment's
 * size. a trail body takes the radius last set each time it registers */
BoundingSphere stagelast_trail_sphere = {{0.0F, 0.0F, 0.0F}, 3.0F};
CollisionModel stagelast_trail_model = {SHAPE_SPHERE,
                                        29,
                                        &stagelast_trail_sphere,
                                        0,
                                        {0},
                                        {0},
                                        {1.0F, 1.0F, 1.0F},
                                        {0},
                                        0,
                                        0};
TrailStep stagelast_trail_steps[] = {start_trail, extend_trail, retract_trail,
                                     finish_trail};
NinjaMaterial stagelast_trail_material = {0.0F, 0.0F, 0.0F, 0.0F};
