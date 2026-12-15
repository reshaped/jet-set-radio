#include "archives/buffers.h"
#include "stages/models.h"

#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + STAGE1_OFFSET(offset)))
#define TEX(id) (&stage1_textures.set_##id.list)

/* spawn_stage1_group7 passes create_reactive_prop four flags per model.
 * reacts_to_motion_tag and priority are in models.c.
 * reacts_to_delayed_release_tag and sway_enabled are here */
int stage1_group7_reacts_to_delayed_release_tag[STAGE1_GROUP7_COUNT] = {
    0, 0, 0, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

int stage1_group7_sway_enabled[STAGE1_GROUP7_COUNT] = {
    0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

Motion *stage1_group7_motion = MOTION(0x2bc0e0);

Model *stage1_object_model_a = MODEL(0x0e783c);
Motion *stage1_object_motion_a = MOTION(0x28f9b0);
TextureList *stage1_object_texture_a = TEX(329);
Model *stage1_object_model_b = MODEL(0x0e9160);
Motion *stage1_object_motion_b = MOTION(0x2907c4);
TextureList *stage1_object_texture_b = TEX(330);
Model *stage1_object_model_c = MODEL(0x0e92a4);
Motion *stage1_object_motion_c = MOTION(0x28fa7c);
Model *stage1_object_model_d = MODEL(0x0e94c8);
TextureList *stage1_object_texture_d = TEX(332);
