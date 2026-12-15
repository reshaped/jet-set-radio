#include "stages/grind_square/animated.h"

/* the platform draws its LOD model beyond 500 units of the camera */
#define LOD_DISTANCE_SQ 250000.0F

void draw_stage6_animated(Stage6Animated *prop)
{
    Model *model;
    TextureList *textures;

    if (stage_in_range(prop->position.x, prop->position.z)) {
        njControl3D(0);
        update_uv_animation(prop->model, prop->scroll);
        model = prop->model;
        textures = prop->textures;
        if (!(camera_distance_squared(&prop->position) < LOD_DISTANCE_SQ)) {
            model = prop->lod_model;
            textures = prop->lod_textures;
        }
        njSetTexture(textures);
        draw_motion(model, prop->motion, prop->frame, MESH_EASY);
    }
}

void destroy_stage6_animated(Stage6Animated *prop)
{
    free_collision_group(prop->collision);
    free_body(prop->body);
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}
