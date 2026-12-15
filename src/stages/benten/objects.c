#include "archives/buffers.h"
#include "stages/spawn_tables.h"

#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + STAGE3_OFFSET(offset)))
#define KEYMOTION(offset) ((KeyMotion *)(stage_buffer + STAGE3_OFFSET(offset)))

CameraMap *stage3_camera = (CameraMap *)(stage_buffer + 0x006ce0);
void *stage3_special_collision = stage_buffer + STAGE3_OFFSET(0x262bd0);
EffectMap *stage3_volumes_map =
    (EffectMap *)(stage_buffer + STAGE3_OFFSET(0x27aef0));
Model *stage3_backdrop_c = MODEL(0x1c7b98);
Model *stage3_backdrop_a = MODEL(0x1c5af4);
TextureList *stage3_backdrop_texture = &stage3_textures.set_717.list;

Model *stage3_group6_models[12] = {
#include "content/stage3_group6_models.inc"
};
Model *stage3_group6_alt_models[12] = {
#include "content/stage3_group6_alt_models.inc"
};
signed char stage3_group6_sounds[12] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 2};
KeyMotion *stage3_group6_motions[4] = {
    KEYMOTION(0x2d2c00),
    KEYMOTION(0x2d2c00),
    KEYMOTION(0x2d613c),
    KEYMOTION(0x2d613c),
};
CollisionModel *stage3_group6_collision[12] = {
#include "content/stage3_group6_collision.inc"
};
CollisionModel *stage3_group6_alt_collision[12] = {
#include "content/stage3_group6_alt_collision.inc"
};
FollowShape *stage3_group6_volumes[12] = {
#include "content/stage3_group6_volumes.inc"
};

/* spawn_stage3_group7 indexes each group 7 table, here and in
 * object_textures.c, by the placement's model ID */
Model *stage3_group7_models[13] = {
#include "content/stage3_group7_models.inc"
};
Model *stage3_group7_alt_models[13] = {
#include "content/stage3_group7_alt_models.inc"
};
Model *stage3_group7_b_models[13] = {
#include "content/stage3_group7_b_models.inc"
};
Model *stage3_group7_b_alt_models[13] = {
#include "content/stage3_group7_b_alt_models.inc"
};
Model *stage3_group7_c_models[13] = {
#include "content/stage3_group7_c_models.inc"
};
Model *stage3_group7_c_alt_models[13] = {
#include "content/stage3_group7_c_alt_models.inc"
};
CollisionModel *stage3_group7_collision[13] = {
#include "content/stage3_group7_collision.inc"
};
CollisionModel *stage3_group7_alt_collision[10] = {
#include "content/stage3_group7_alt_collision.inc"
};
/* these four tables give create_reactive_prop's arguments of the same names,
 * by model ID */
int stage3_group7_reacts_to_motion_tag[10] = {1, 0, 1, 1, 1, 1, 1, 1, 1, 0};
int stage3_group7_priority[10] = {1, 0, 0, 1, 1, 1, 1, 0, 0, 0};
int stage3_group7_reacts_to_delayed_release_tag[10] = {1, 0, 1, 1, 1,
                                                       1, 1, 1, 1, 0};
int stage3_group7_sway_enabled[10] = {1, 0, 1, 1, 1, 1, 1, 1, 1, 1};
Motion *stage3_group7_motion = MOTION(0x2da5e4);

/* start_benten_stage copies each into the stage_object_model_ or
 * stage_object_motion_ variable of the same letter */
Model *stage3_object_model_a = MODEL(0x0c5a5c);
Motion *stage3_object_motion_a = MOTION(0x2d8d30);
Model *stage3_object_model_b = MODEL(0x0c7380);
Motion *stage3_object_motion_b = MOTION(0x2d9a78);
Model *stage3_object_model_c = MODEL(0x0c765c);
Motion *stage3_object_motion_c = MOTION(0x2d620c);
Model *stage3_object_model_d = MODEL(0x0c7438);
