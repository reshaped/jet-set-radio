/* the prop items' collision model and offset, and the materials the prop
 * effects fade */
#include "collision/body_model.h"
#include "draw/material.h"

/* draw_prop_effect fades a copy of prop_effect_material, and the effect's
 * queued draw a copy of prop_command_material. nothing writes either */
NinjaMaterial prop_effect_material = {0, 0, 0, 0};
NinjaMaterial prop_command_material = {0, 0, 0, 0};

static BoundingSphere item_sphere = {{0, 0, 0}, 2.0F};
CollisionModel prop_item_model = {
    SHAPE_SPHERE, 25,        &item_sphere, 0,
    {0, 0, 0},    {0, 0, 0}, {1, 1, 1},    {0.011872F, 0.531836F, 0.062383F}};
Vec3 prop_item_offset = {6.0F, 0, 0};
