#include "task/task.h"
#include "enemy/rivals/scene_trio.h"
#include "event/script_effects.h"
#include "draw/material.h"

NinjaMaterial fading_prop_material = {0};
NinjaMaterial fading_prop_command_material = {0};
int selection_events_enabled = 1;

#pragma section MOTION

NinjaMaterial script_overlay_fade_material = {0};
NinjaMaterial script_impact_fade_material = {0};

TaskCallback trio_motion_steps[3] = {
    scene_trio_motion_idle, scene_trio_motion_move, scene_trio_motion_react};

#pragma section MODEL

int throw_pickup_kinds[4] = {0, 1, 2, 3};

TaskCallback thrown_model_steps[3] = {thrown_model_launch, thrown_model_fly,
                                      thrown_model_impact};
