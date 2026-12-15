#ifndef JGR_STAGE_MODELS_H
#define JGR_STAGE_MODELS_H

#include "archives/buffers.h"
#include "collision/model.h"
#include "collision/follow.h"
#include "motion/uv.h"
#include "stages/textures.h"

/* the motion at offset in stage_buffer. it is valid until the next stage
 * archive loads there */
#define STAGE_MOTION(offset) ((Motion *)(STAGE_BUFFER_ADDRESS + (offset)))

/* each takes an offset into the US release's stage 1 or stage 3 archive.
 * the European and Japanese stage 1 archives insert 0x2c4 bytes at
 * 0x1e9804. their stage 3 archives insert 0xc0 bytes before any offset
 * these name */
#if defined(JGR_EU) || defined(JGR_JP)
#define STAGE1_OFFSET(offset)                                                  \
    ((offset) < 0x1e9804 ? (offset) : (offset) + 0x2c4)
#define STAGE3_OFFSET(offset) ((offset) + 0xc0)
#else
#define STAGE1_OFFSET(offset) (offset)
#define STAGE3_OFFSET(offset) (offset)
#endif

/* De La Jet Set Radio's STAGE6.AFS has 0x8af0 more bytes at its start.
 * its UV animation tables lie there, which the other releases keep in the
 * program */
#ifdef JGR_JP
#define STAGE6_OFFSET(offset) ((offset) + 0x8af0)
#else
#define STAGE6_OFFSET(offset) (offset)
#endif

/* Shibuya's spawn code gives these motions and key tracks to its group 4
 * placements, by model ID */
extern KeyMotion *stage1_one_way_track;
extern Motion *stage1_motion_0, *stage1_motion_1, *stage1_motion_2;
extern KeyMotion *stage1_track;

/* collision outside the cell placements. Shibuya makes a group of each
 * non-null entry once, and registers every group on each collision pass */
extern CollisionModel *stage1_extra_collision[41];

extern Model *stage1_backdrop_a, *stage1_backdrop_b;
extern TextureList *stage1_backdrop_b_texture;
extern Model *stage1_object_model_a, *stage1_object_model_b;
extern Model *stage1_object_model_c, *stage1_object_model_d;
extern TextureList *stage1_object_texture_a, *stage1_object_texture_b,
    *stage1_object_texture_d;
extern Motion *stage1_object_motion_a, *stage1_object_motion_b,
    *stage1_object_motion_c;

/* a district's tables for one group run in parallel: a placement's model
 * ID selects the entry of each */
extern Model *stage1_group0_models[165];
extern TextureList *stage1_group0_textures[165];
extern Model *stage1_group0_lod_models[165];
extern TextureList *stage1_group0_lod_textures[165];
extern Model *stage1_group1_models[1];
extern TextureList *stage1_group1_textures[1];
extern Model *stage1_group2_models[50];
extern TextureList *stage1_group2_textures[50];
extern Model *stage1_group2_lod_models[50];
extern TextureList *stage1_group2_lod_textures[50];
extern Model *stage1_group3_models[54];
extern TextureList *stage1_group3_textures[54];
extern Model *stage1_group3_lod_models[54];
extern TextureList *stage1_group3_lod_textures[54];
extern CollisionModel *stage1_group3_collision[54];
extern Model *stage1_group4_models[28];
extern TextureList *stage1_group4_textures[28];
extern CollisionModel *stage1_group4_collision[28];
extern Model *stage1_group5_models[34];
extern Model *stage1_group6_models[9];
extern Model *stage1_group6_alt_models[9];
extern CollisionModel *stage1_group6_collision[9];
extern CollisionModel *stage1_group6_alt_collision[9];
extern TextureList *stage1_group6_textures[9];
extern int stage1_group6_sounds[9];
extern FollowShape *stage1_group6_volumes[9];
extern KeyMotion *stage1_group6_motions[8];

#define STAGE1_GROUP7_COUNT 18
extern Model *stage1_group7_models[STAGE1_GROUP7_COUNT];
extern Model *stage1_group7_alt_models[STAGE1_GROUP7_COUNT];
extern TextureList *stage1_group7_textures[STAGE1_GROUP7_COUNT];
extern Model *stage1_group7_b_models[STAGE1_GROUP7_COUNT];
extern Model *stage1_group7_b_alt_models[STAGE1_GROUP7_COUNT];
extern TextureList *stage1_group7_b_textures[STAGE1_GROUP7_COUNT];
extern Model *stage1_group7_c_models[STAGE1_GROUP7_COUNT];
extern Model *stage1_group7_c_alt_models[STAGE1_GROUP7_COUNT];
extern TextureList *stage1_group7_c_textures[STAGE1_GROUP7_COUNT];
extern CollisionModel *stage1_group7_collision[STAGE1_GROUP7_COUNT];
extern CollisionModel *stage1_group7_alt_collision[STAGE1_GROUP7_COUNT];
extern int stage1_group7_reacts_to_motion_tag[STAGE1_GROUP7_COUNT];
extern int stage1_group7_priority[STAGE1_GROUP7_COUNT];
extern int stage1_group7_reacts_to_delayed_release_tag[STAGE1_GROUP7_COUNT],
    stage1_group7_sway_enabled[STAGE1_GROUP7_COUNT];

/* Kogane's spawn code gives these motions and key track to its
 * placements, by model ID */
extern Motion *stage2_motion_0, *stage2_motion_1, *stage2_motion_2;
extern Motion *stage2_motion_3, *stage2_motion_4, *stage2_motion_5;
extern Motion *stage2_motion_6, *stage2_motion_7, *stage2_motion_8;
extern Motion *stage2_motion_9, *stage2_motion_10;
extern KeyMotion *stage2_track;

/* the display models. init_display gives areas 0 and 3 the first, and
 * area 1 the second */
extern Model *stage2_object_model_a, *stage2_object_model_b;
extern TextureList *stage2_object_texture_a, *stage2_object_texture_b;

extern Model *stage2_backdrop_a, *stage2_backdrop_b, *stage2_backdrop_c;
extern TextureList *stage2_backdrop_b_texture, *stage2_backdrop_c_texture;

extern Model *stage2_group0_models[101];
extern TextureList *stage2_group0_textures[101];
extern Model *stage2_group0_lod_models[101];
extern TextureList *stage2_group0_lod_textures[101];
extern Model *stage2_group1_models[327];
extern TextureList *stage2_group1_textures[327];
extern Model *stage2_group2_models[77];
extern TextureList *stage2_group2_textures[77];
extern Model *stage2_group2_lod_models[77];
extern TextureList *stage2_group2_lod_textures[77];
extern CollisionModel *stage2_group2_collision[77];
extern Model *stage2_group3_models[91];
extern TextureList *stage2_group3_textures[91];
extern Model *stage2_group3_lod_models[91];
extern TextureList *stage2_group3_lod_textures[91];
extern CollisionModel *stage2_group3_collision[91];
extern Model *stage2_group4_models[60];
extern Model *stage2_group5_models[2];
extern CollisionModel *stage2_group5_collision[2];
extern TextureList *stage2_group5_textures[2];
extern KeyMotion *stage2_group5_motions[15];
extern Model *stage2_group6_models[1];
extern Model *stage2_group6_alt_models[1];
extern TextureList *stage2_group6_textures[1];
extern CollisionModel *stage2_group6_collision[1];

extern Model *stage3_backdrop_a, *stage3_backdrop_c;
/* the texture list of both stage3_backdrop_a and stage3_backdrop_c */
extern TextureList *stage3_backdrop_texture;
extern Model *stage3_object_model_a, *stage3_object_model_b;
extern Model *stage3_object_model_c, *stage3_object_model_d;
extern TextureList *stage3_object_texture_a, *stage3_object_texture_b,
    *stage3_object_texture_d;
extern Motion *stage3_object_motion_a, *stage3_object_motion_b,
    *stage3_object_motion_c;

extern Model *stage3_group0_models[115];
extern TextureList *stage3_group0_textures[115];
extern Model *stage3_group0_lod_models[115];
extern TextureList *stage3_group0_lod_textures[115];
extern Model *stage3_group1_models[88];
extern TextureList *stage3_group1_textures[88];
extern Model *stage3_group2_models[239];
extern TextureList *stage3_group2_textures[239];
extern CollisionModel *stage3_group2_collision[239];
extern Model *stage3_group3_models[70];
extern TextureList *stage3_group3_textures[70];
extern CollisionModel *stage3_group3_collision[71];
extern Model *stage3_group3_alt_models[71];
extern Model *stage3_group4_models[32];
extern TextureList *stage3_group4_textures[32];
extern UvAnimation *stage3_group4_uv[32];
extern Model *stage3_group5_models[7];
extern TextureList *stage3_group5_textures[7];
extern UvAnimation *stage3_group5_uv[7];
extern CollisionModel *stage3_group5_collision[8];

extern Model *stage5_backdrop;
extern Model *stage5_object_a, *stage5_object_b, *stage5_object_c,
    *stage5_object_d;
extern Motion *stage5_motion_a, *stage5_motion_b, *stage5_motion_c;
extern TextureList *stage5_texture_a, *stage5_texture_b, *stage5_texture_d,
    *stage5_train_texture;

extern Model *stage5_group0_models[57];
extern TextureList *stage5_group0_textures[57];
extern Model *stage5_group0_lod_models[57];
extern TextureList *stage5_group0_lod_textures[57];
extern Model *stage5_group1_models[83];
extern TextureList *stage5_group1_textures[83];
extern Model *stage5_group1_lod_models[83];
extern TextureList *stage5_group1_lod_textures[83];
extern Model *stage5_group2_models[36];
extern TextureList *stage5_group2_textures[36];
extern CollisionModel *stage5_group2_collision[36];
extern Model *stage5_group2_lod_models[36];
extern TextureList *stage5_group2_lod_textures[36];
extern Model *stage5_group3_models[20];
extern TextureList *stage5_group3_textures[20];
extern Model *stage5_group3_lod_models[20];
extern TextureList *stage5_group3_lod_textures[20];
extern CollisionModel *stage5_group3_collision[20];
extern Model *stage5_group4_models[27];

extern Model *stage6_backdrop_a, *stage6_backdrop_b, *stage6_backdrop_alt;
extern Model *stage6_object_a, *stage6_object_b, *stage6_object_b_alt,
    *stage6_object_c, *stage6_object_d;
extern Motion *stage6_motion_a, *stage6_motion_c;
extern TextureList *stage6_texture_a, *stage6_texture_b, *stage6_texture_c,
    *stage6_texture_d;

extern Model *stage6_group0_models[57];
extern TextureList *stage6_group0_textures[57];
extern Model *stage6_group0_lod_models[57];
extern TextureList *stage6_group0_lod_textures[57];
extern Model *stage6_group1_models[2];
extern TextureList *stage6_group1_textures[2];
extern Model *stage6_group2_models[9];
extern TextureList *stage6_group2_textures[9];
extern Model *stage6_group2_lod_models[9];
extern TextureList *stage6_group2_lod_textures[9];
extern Model *stage6_group3_models[36];
extern TextureList *stage6_group3_textures[36];
extern Model *stage6_group3_lod_models[36];
extern TextureList *stage6_group3_lod_textures[36];
extern CollisionModel *stage6_group3_collision[36];

extern Model *stagelast_background_model;
extern TextureList *stagelast_background_textures;
extern Motion *stagelast_background_motion;
extern Vec3 stagelast_positions[2], stagelast_cardinal_points[4];
/* the skater's facing at stagelast_positions[1], where the final stage
 * places it after each contact event */
extern Angles stagelast_rotation;
/* entries 0 to 3 of each stagelast_group table are the four group
 * targets'. entries 4 and 5, where a table has them, are the alternate
 * group's */
extern Model *stagelast_group_models[5], *stagelast_group_alt_models[6];
extern TextureList *stagelast_group_textures[5];
extern Motion *stagelast_group_motions[5],
    *stagelast_group_collision_motions[6];
extern Motion *stagelast_group_overlays[4],
    *stagelast_group_collision_overlays[4];
extern CollisionModel *stagelast_group_collision[6];

/* once the alternate group has FINAL_ALT_CLEAR set, it also draws this
 * model at its joint 63. stagelast_joint63 holds that joint's matrix */
extern TextureList *stagelast_set23_textures;
extern Model *stagelast_set23_model;

/* Kogane's and Benten's collision outside the cell placements, used as
 * stage1_extra_collision is */
extern CollisionModel *stage2_extra_collision[45];
extern CollisionModel *stage3_extra_collision[10];

/* a model ID indexes every Benten group 7 table. it must be below 10,
 * though the model tables hold 13 */
extern Model *stage3_group7_models[13], *stage3_group7_alt_models[13];
extern Model *stage3_group7_b_models[13], *stage3_group7_b_alt_models[13];
extern Model *stage3_group7_c_models[13], *stage3_group7_c_alt_models[13];
extern TextureList *stage3_group7_textures[10], *stage3_group7_b_textures[10];
extern TextureList *stage3_group7_c_textures[10];
extern CollisionModel *stage3_group7_collision[13],
    *stage3_group7_alt_collision[10];
extern int stage3_group7_reacts_to_motion_tag[10];
/* a nonzero priority reserves the prop's child an ID from
 * TASK_PRIORITY_PROP_FIRST to TASK_PRIORITY_PROP_LAST. it also lets the
 * child react to TAG_PROP_RELEASE */
extern int stage3_group7_priority[10];
extern int stage3_group7_reacts_to_delayed_release_tag[10],
    stage3_group7_sway_enabled[10];
/* every Benten group 7 prop takes this as its track_b, and none has a
 * track_c */
extern Motion *stage3_group7_motion;

/* every Shibuya group 7 prop takes this as its track_b, and none has a
 * track_c */
extern Motion *stage1_group7_motion;

#endif
