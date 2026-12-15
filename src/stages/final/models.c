#include "archives/buffers.h"
#include "textures/interface.h"
#include "motion/angles.h"
#include "stages/models.h"
#include "stages/maps.h"

/* STAGELAST.AFS member 1 loads at stage_buffer, where MODEL, MOTION,
 * COLLISION and TARGETS take their offsets. TEX names member 0's texture
 * lists */
#define TEX(id) &stagelast_00_set_##id
#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + (offset)))
#define COLLISION(offset) ((CollisionModel *)(stage_buffer + (offset)))
#define TARGETS(offset) ((StageObject **)(stage_buffer + (offset)))

TextureList *stagelast_group_textures[] = {
    TEX(024), TEX(025), TEX(026), TEX(028), TEX(027),
};
Model *stagelast_group_models[] = {
    MODEL(0x078c00), MODEL(0x07ef40), MODEL(0x08032c),
    MODEL(0x09f1c0), MODEL(0x098e94),
};
Motion *stagelast_group_motions[] = {
    MOTION(0x0b42b4), MOTION(0x0b7e14), MOTION(0x0b7e8c),
    MOTION(0x0ccb9c), MOTION(0x0c903c),
};
CollisionModel *stagelast_group_collision[] = {
    COLLISION(0x1e57ac), COLLISION(0x1e9b20), COLLISION(0x1ea148),
    COLLISION(0x1ee4bc), COLLISION(0x1f10d4), COLLISION(0x1f478c),
};
Motion *stagelast_group_collision_motions[] = {
    MOTION(0x0aad64), MOTION(0x0aeb44), MOTION(0x0aeb9c),
    MOTION(0x0b423c), MOTION(0x0af7fc), MOTION(0x0b045c),
};
Motion *stagelast_group_overlays[] = {
    MOTION(0x142f5c),
    MOTION(0x15a724),
    MOTION(0x165b9c),
    MOTION(0x17d364),
};
Motion *stagelast_group_collision_overlays[] = {
    MOTION(0x1049fc),
    MOTION(0x11c444),
    MOTION(0x123c9c),
    MOTION(0x13b6e4),
};
Model *stagelast_group_alt_models[] = {
    MODEL(0x030964), MODEL(0x034cbc), MODEL(0x035408),
    MODEL(0x04011c), MODEL(0x0384fc), MODEL(0x03bdc4),
};
StageObject **stagelast_group_targets = TARGETS(0x1fc928);

TextureList *stagelast_background_textures = TEX(029);
Model *stagelast_background_model = MODEL(0x0aace0);
Motion *stagelast_background_motion = MOTION(0x0f77a4);

TextureList *stagelast_set21_textures = TEX(021);
Model *stagelast_set21_model = MODEL(0x06998c);
Motion *stagelast_set21_motions[] = {MOTION(0x182b9c), MOTION(0x1a8a44)};
TextureList *stagelast_set22_textures = TEX(022);
Model *stagelast_set22_model = MODEL(0x06ed40);
TextureList *stagelast_set23_textures = TEX(023);
Model *stagelast_set23_model = MODEL(0x0774b4);

TextureList *stagelast_set17_textures = TEX(017);
Model *stagelast_set17_model = MODEL(0x05115c);
Motion *stagelast_set17_motions[] = {
    MOTION(0x1d4764), MOTION(0x1d692c), MOTION(0x1e2dac),
    MOTION(0x1da508), MOTION(0x1e51e8),
};
StageObject **stagelast_set17_targets = TARGETS(0x1fcf50);

TextureList *stagelast_set04_textures = TEX(004);
TextureList *stagelast_set06_textures = TEX(006);
Model *stagelast_set04_model = MODEL(0x04562c);
Model *stagelast_set06_model = MODEL(0x049e58);
Motion *stagelast_pair_motions[] = {MOTION(0x1d02a4), MOTION(0x1d2bcc)};

TextureList *stagelast_set00_textures = TEX(000);
TextureList *stagelast_set02_textures = TEX(002);
Model *stagelast_set00_model = MODEL(0x00f8c8);
Model *stagelast_set02_model = MODEL(0x02861c);
Motion *stagelast_set00_motion = MOTION(0x1cd97c);
CollisionModel *stagelast_set00_collision = COLLISION(0x1f4e78);

TextureList *stagelast_set01_textures = TEX(001);
TextureList *stagelast_set03_textures = TEX(003);
Model *stagelast_set01_model = MODEL(0x023380);
Model *stagelast_set03_model = MODEL(0x030220);
CollisionModel *stagelast_set01_collision = COLLISION(0x1f9ff4);

TextureList *stagelast_set10_textures = TEX(010);
Model *stagelast_set10_models[] = {
    MODEL(0x04ab84),
    MODEL(0x04ac3c),
    MODEL(0x04aa14),
    MODEL(0x04aacc),
};
Model *stagelast_set10_alt_models[] = {
    MODEL(0x04af1c), MODEL(0x04afd4), MODEL(0x04adac),
    MODEL(0x04ae64), MODEL(0x04acf4),
};

Vec3 stagelast_positions[] = {
    {40.0F, 200.0F, 40.0F},
    {3.02F, -1.55F, 242.097F},
};
Angles stagelast_rotation = {0, ANGLE_HALF_TURN, 0};
Vec3 stagelast_cardinal_points[] = {
    {0.0F, 0.0F, -700.0F},
    {-700.0F, 0.0F, 0.0F},
    {0.0F, 0.0F, 700.0F},
    {700.0F, 0.0F, 0.0F},
};
int stagelast_reserved[1] = {0};
