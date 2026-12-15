#include "archives/buffers.h"
#include "stages/placements.h"
#include "stages/spawn_tables.h"

#define MODEL(offset) ((Model *)(stage_buffer + STAGE6_OFFSET(offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + STAGE6_OFFSET(offset)))

/* nothing reads this word. in the image, stage6_camera after it starts on an
 * eight-byte boundary */
int stage6_group3_reserved[1] = {0};
CameraMap *stage6_camera =
    (CameraMap *)(stage_buffer + STAGE6_OFFSET(0x00d668));
void *stage6_special_collision = stage_buffer + STAGE6_OFFSET(0x16757c);
StageObject ***stage6_object_lists =
    (StageObject ***)(stage_buffer + STAGE6_OFFSET(0x009708));
Model *stage6_backdrop_a = MODEL(0x1352a4);
Model *stage6_backdrop_b = MODEL(0x134ec8);
Model *stage6_backdrop_alt;

Model *stage6_group4_models[16] = {
#include "content/stage6_group4_models.inc"
};
Model *stage6_group4_alt_models[16] = {
#include "content/stage6_group4_alt_models.inc"
};
/* each model's sound ID, which spawn_stage6_model passes on as
 * create_stage_spawn's sound */
signed char stage6_group4_sounds[16] = {0};
KeyMotion *stage6_group4_motions[16] = {0};
CollisionModel *stage6_group4_collision[16] = {
#include "content/stage6_group4_collision.inc"
};
CollisionModel *stage6_group4_alt_collision[16] = {0};
FollowShape *stage6_group4_volumes[16] = {0};

Model *stage6_group5_models[17] = {
#include "content/stage6_group5_models.inc"
};
Model *stage6_group5_alt_models[17] = {
#include "content/stage6_group5_alt_models.inc"
};
Model *stage6_group5_b_models[17] = {
#include "content/stage6_group5_b_models.inc"
};
Model *stage6_group5_b_alt_models[17] = {
#include "content/stage6_group5_b_alt_models.inc"
};
Model *stage6_group5_c_models[17] = {0};
Model *stage6_group5_c_alt_models[17] = {0};
CollisionModel *stage6_group5_collision[17] = {
#include "content/stage6_group5_collision.inc"
};
CollisionModel *stage6_group5_alt_collision[17] = {0};
/* spawn_stage6_group5 passes create_reactive_prop these four flags per
 * model */
int stage6_group5_reacts_to_motion_tag[17] = {0};
int stage6_group5_priority[17] = {0};
int stage6_group5_reacts_to_delayed_release_tag[17] = {0};
int stage6_group5_sway_enabled[17] = {
    0, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
};
Motion *stage6_group5_motion = MOTION(0x1fca9c);

/* bind_stage6_objects copies these into the stage_object_ slots */
Model *stage6_object_a = MODEL(0x0727e8);
Motion *stage6_motion_a = MOTION(0x1fb1e8);
Model *stage6_object_b = MODEL(0x07410c);
Model *stage6_object_b_alt = MODEL(0x07410c);
Model *stage6_object_c = MODEL(0x0743e8);
Motion *stage6_motion_c = MOTION(0x1f86c4);
Model *stage6_object_d = MODEL(0x0741c4);
int stage6_objects_reserved[1] = {0};

float stage6_lod_distance_0 = 400.0F;
float stage6_lod_distance_1 = 250.0F;
float stage6_lod_distance_2 = 250.0F;
float stage6_lod_distance_3 = 250.0F;
float stage6_draw_distance_0 = 3000.0F;
float stage6_draw_distance_1 = 2000.0F;
float stage6_draw_distance_2 = 2000.0F;
float stage6_draw_distance_3 = 2000.0F;

#define NEAR (400.0F * 400.0F)
#define FAR (500.0F * 500.0F)
/* nothing reads this table */
float stage6_cell_distance_squared[STAGE6_CELL_COUNT] = {
    NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, FAR,  NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, FAR,  FAR,  FAR,
    FAR,  FAR,  FAR,  FAR,  FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, NEAR, NEAR, NEAR, FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR,
    NEAR, NEAR, FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
    FAR,  FAR,  FAR,  NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, FAR,  FAR,
    FAR,  NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR, NEAR,
};
