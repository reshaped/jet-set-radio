#include "draw/material.h"
#include "motion/vec3.h"

#pragma aligndata8(one_way_prop_axis)
Vec3 one_way_prop_axis = {-1, 0, 0};

#pragma aligndata8(two_way_prop_axis)
Vec3 two_way_prop_axis = {-1, 0, 0};

#pragma aligndata8(one_way_group_prop_axis)
Vec3 one_way_group_prop_axis = {-1, 0, 0};

#pragma aligndata8(stage_spawn_probe)
Vec3 stage_spawn_probe = {0, 0, 10};

/* draw_stage_spawn sets the alpha on its local copy */
NinjaMaterial stage_spawn_material = {0, 0, 0, 0};
