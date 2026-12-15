#include "archives/buffers.h"
#include "stages/placements.h"
#include "stages/spawn_tables.h"

#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define KEYMOTION(offset) ((KeyMotion *)(stage_buffer + (offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + (offset)))

CameraMap *stage5_camera = (CameraMap *)(stage_buffer + 0x011a10);
void *stage5_special_collision = stage_buffer + 0x13b3d4;
StageObject ***stage5_object_lists = (StageObject ***)(stage_buffer + 0x00cdb0);
Model *stage5_backdrop = MODEL(0x1079a4);

Model *stage5_group5_models[16] = {
#include "content/stage5_group5_models.inc"
};
Model *stage5_group5_alt_models[16] = {
#include "content/stage5_group5_alt_models.inc"
};
signed char stage5_group5_sounds[16] = {0};
KeyMotion *stage5_group5_motions[2] = {
    KEYMOTION(0x15ad20),
    KEYMOTION(0x15c77c),
};
CollisionModel *stage5_group5_collision[16] = {
#include "content/stage5_group5_collision.inc"
};
CollisionModel *stage5_group5_alt_collision[16] = {
#include "content/stage5_group5_alt_collision.inc"
};
FollowShape *stage5_group5_volumes[16] = {
#include "content/stage5_group5_volumes.inc"
};

/* the model and collision tables have 17 entries, and the three texture
 * tables in object_textures.c have 16. a group 6 placement with model ID 16
 * makes spawn_stage5_group6 read past the texture tables */
Model *stage5_group6_models[17] = {
#include "content/stage5_group6_models.inc"
};
Model *stage5_group6_alt_models[17] = {
#include "content/stage5_group6_alt_models.inc"
};
Model *stage5_group6_b_models[17] = {
#include "content/stage5_group6_b_models.inc"
};
Model *stage5_group6_b_alt_models[17] = {
#include "content/stage5_group6_b_alt_models.inc"
};
Model *stage5_group6_c_models[17] = {0};
Model *stage5_group6_c_alt_models[17] = {0};
CollisionModel *stage5_group6_collision[17] = {
#include "content/stage5_group6_collision.inc"
};
CollisionModel *stage5_group6_alt_collision[17] = {0};
/* these four tables give create_reactive_prop's arguments of the same names,
 * by model ID */
int stage5_group6_reacts_to_motion_tag[17] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 0,
};
int stage5_group6_priority[17] = {0};
int stage5_group6_reacts_to_delayed_release_tag[17] = {0};
int stage5_group6_sway_enabled[17] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
};

Motion *stage5_group6_motion = MOTION(0x160ebc);

/* bind_stage5_objects copies each into the stage_object_model_ or
 * stage_object_motion_ variable of the same letter */
Model *stage5_object_a = MODEL(0x04af0c);
Motion *stage5_motion_a = MOTION(0x15f608);
Model *stage5_object_b = MODEL(0x04c830);
Motion *stage5_motion_b = MOTION(0x160350);
Model *stage5_object_c = MODEL(0x04cb0c);
Motion *stage5_motion_c = MOTION(0x15cae4);
Model *stage5_object_d = MODEL(0x04c8e8);

/* nothing reads stage5_lod_distance_3 or stage5_draw_distance_3 */
float stage5_lod_distance_0 = 250.0F;
float stage5_lod_distance_1 = 250.0F;
float stage5_lod_distance_2 = 250.0F;
float stage5_lod_distance_3 = 250.0F;
float stage5_draw_distance_4 = 400.0F;
float stage5_draw_distance_0 = 4000.0F;
float stage5_draw_distance_1 = 4000.0F;
float stage5_draw_distance_2 = 4000.0F;
float stage5_draw_distance_3 = 4000.0F;

#define NEAR (400.0F * 400.0F)
#define FAR (500.0F * 500.0F)
/* nothing reads this table or stage5_distance_reserved. the table has 68
 * entries for 71 cells */
float stage5_cell_distance_squared[68] = {
    NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, FAR,  NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, FAR,  FAR,  FAR,
    FAR,  FAR,  FAR,  FAR,  FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, NEAR, NEAR, NEAR, FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
};
int stage5_distance_reserved[1] = {0};
