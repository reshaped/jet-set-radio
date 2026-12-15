#ifndef JGR_STAGELAST_GROUP_H
#define JGR_STAGELAST_GROUP_H

#include "enemy/final/stagelast_set00.h"
#include "effect/effect_motion.h"

typedef struct {
    Task task;
    int index, delay;
    Model *model;
    TextureList *textures;
    /* base and collision_base are 0 until the overlay starts. motion and
     * collision_motion are then one-frame buffers the group owns.
     * update_group_target bakes each from a base and its overlay */
    Motion *motion, *base, *overlay;
    Motion *collision_motion, *collision_base, *collision_overlay;
    int frame, base_frame, overlay_frame;
    CollisionGroup *collision;
    Hit *hits;
    Model *alternate_model;
    TargetState *target;
    Model *effect;
    Motion *effect_motion;
    float effect_frame;
    SoundEffect *completion_sound, *moving_sound;
} GroupTarget;

void init_group_target(GroupTarget *group, void *arg);
void destroy_group_target(GroupTarget *group);
/* three seconds after its target is completed, a group advances
 * stagelast_phase once and starts its overlay. the group deletes itself
 * when the overlay ends, or once stagelast_phase reaches FINAL_PREPARE_CLEAR */
void update_group_target(GroupTarget *group);
void draw_group_target(Task *task);

/* motion_matrices writes joint 1's matrix through this. update_group_target
 * transforms the target under that matrix */
extern JointMatrix stagelast_group_joints[];
/* where groups 1 and 3, by GroupTarget.index, play their moving sound */
extern Vec3 stagelast_group_sound_positions[4];

#endif
